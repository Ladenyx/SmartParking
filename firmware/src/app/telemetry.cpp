#include "telemetry.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <slot_logic.h>
#include <light_logic.h>
#include <gate_type.h>
#include <led_type.h>
#include "sensors/light_sensor.h"
#include "sensors/ultrasonic.h"
#include "actuators/barrier.h"
#include "actuators/status_led.h"
#include "net/mqtt_link.h"
#include "config.h"
#include "topics.h"
#include <cstring>

namespace Telemetry {
namespace {
constexpr unsigned long READ_INTERVAL_MS = 500;

const UltrasonicSensor* ultrasonicDevice = nullptr;
const LightSensor* lightDevice = nullptr;
Barrier* barrierDevice = nullptr;
StatusLed* statusLedDevice = nullptr;

SlotLogic::SlotStatus currentSlotStatus = SlotLogic::SlotStatus::UNKNOWN;
bool slotFirstSent = false;
unsigned long lastSlotReadMs = 0;
unsigned long lastSlotSendMs = 0;

bool lightFirstSent = false;
int lastSentLightPercent = -1;
unsigned long lastLightReadMs = 0;
unsigned long lastLightSendMs = 0;

void publishAck(
    const char* topic,
    const char* field,
    const char* value,
    const char* cmdId,
    bool ok,
    const char* error
) {
    JsonDocument doc;
    doc["cmd_id"] = cmdId;
    doc[field] = value;
    doc["ok"] = ok;
    doc["error"] = error;
    doc["uptime_ms"] = millis();

    String payload;
    serializeJson(doc, payload);
    if (!MqttLink::publishRetained(topic, payload.c_str())) {
        Serial.printf("[MQTT] Publish failed: %s\n", topic);
    }
}

void updateSlot(unsigned long now) {
    if (slotFirstSent && (now - lastSlotReadMs < READ_INTERVAL_MS)) {
        return;
    }
    lastSlotReadMs = now;

    if (!ultrasonicDevice) {
        Serial.println("[Ultrasonic] device not initialized");
        return;
    }
    float cm = 0.0f;
    bool valid = ultrasonicDevice->readDistanceCm(cm);

    SlotLogic::OccupancyThresholds thresholds{
        Config::SLOT_OCCUPIED_CM,
        Config::SLOT_EMPTY_CM
    };
    SlotLogic::SlotStatus nextStatus = SlotLogic::classifySlotStatus(valid, cm, currentSlotStatus, thresholds);

    bool statusChanged = (!slotFirstSent) || (nextStatus != currentSlotStatus);
    bool periodicDue = (now - lastSlotSendMs >= Config::TELEMETRY_INTERVAL_MS);
    if (!statusChanged && !periodicDue) {
        return;
    }

    JsonDocument doc;
    if (nextStatus == SlotLogic::SlotStatus::UNKNOWN) {
        doc["distance_cm"] = nullptr;
    } else {
        doc["distance_cm"] = SlotLogic::roundDistanceOneDecimal(cm);
    }
    doc["status"] = SlotLogic::slotStatusToString(nextStatus);
    doc["uptime_ms"] = now;
    char payload[128];
    serializeJson(doc, payload, sizeof(payload));

    if (MqttLink::publishRetained(Topics::SLOT_STATE, payload)) {
        currentSlotStatus = nextStatus;
        slotFirstSent = true;
        lastSlotSendMs = now;
    }
}

/// @brief Cập nhật trạng thái của cảm biến ánh sáng và gửi dữ liệu qua MQTT nếu cần thiết
/// @param now Thời gian hiện tại tính bằng millis()
void updateLight(unsigned long now) {
    if (lightFirstSent && (now - lastLightReadMs) < READ_INTERVAL_MS) {
        return;
    }
    lastLightReadMs = now;

    if (!lightDevice) {
        Serial.println("[Light] device not initialized");
        return;
    }
    uint16_t rawAdc = lightDevice->readRawAdc();
    uint8_t percent = LightLogic::adcToLightPercent(rawAdc, Config::LDR_ADC_DARK, Config::LDR_ADC_BRIGHT);
    bool changed = LightLogic::shouldPublishLightChange(percent, lastSentLightPercent, Config::LDR_CHANGE_THRESHOLD_PCT);
    bool periodicDue = (now - lastLightSendMs >= Config::TELEMETRY_INTERVAL_MS);

    if (!lightFirstSent || changed || periodicDue) {
        JsonDocument doc;
        doc["light_pct"] = percent;
        doc["uptime_ms"] = now;
        char payload[96];
        serializeJson(doc, payload, sizeof(payload));

        if (MqttLink::publishRetained(Topics::LIGHT_STATE, payload)) {
            lightFirstSent = true;
            lastSentLightPercent = percent;
            lastLightSendMs = now;
            Serial.printf("[ID 4 TX] %s\n", payload);
        }
    }
}
} // namespace

void init(
    const UltrasonicSensor& ultrasonic,
    const LightSensor& light,
    Barrier& barrier,
    StatusLed& statusLed
) {
    ultrasonicDevice = &ultrasonic;
    lightDevice = &light;
    barrierDevice = &barrier;
    statusLedDevice = &statusLed;
}

void reset() {
    slotFirstSent = false;
    lightFirstSent = false;
    lastSentLightPercent = -1;
}

void onMqttConnected() {    
    if (!barrierDevice || !statusLedDevice) {
        Serial.println("[Telemetry] Barrier or StatusLed device not initialized");
        return;
    }

    reset();

    publishAck(
        Topics::GATE_STATE,
        "state", GateType::gateStateToString(barrierDevice->currentState()),
        nullptr,
        true,
        nullptr
    );
    publishAck(
        Topics::LED_STATE,
        "color",
        LedType::ledColorToString(statusLedDevice->currentColor()),
        nullptr,
        true,
        nullptr
    );
}

void loop() {
    unsigned long now = millis();
    updateSlot(now);
    updateLight(now);
}

void handleCommand(const char* topic, const uint8_t* payload, unsigned int length) {
    const bool isGate = std::strcmp(topic, Topics::GATE_CMD) == 0;
    const bool isLed = std::strcmp(topic, Topics::LED_CMD) == 0;

    if (!isGate && !isLed) return;
    if (!barrierDevice || !statusLedDevice) {
        Serial.println("[Telemetry] Barrier or StatusLed device not initialized");
        return;
    }

    JsonDocument doc;
    const auto parseError = deserializeJson(doc, reinterpret_cast<const char*>(payload), length);
    if (parseError) {
        Serial.printf("[CMD] Invalid JSON on %s\n", topic);
        return;
    }

    const char* cmdId = doc["cmd_id"].as<const char*>();
    if (!cmdId || cmdId[0] == '\0') {
        Serial.printf("[CMD] Missing cmd_id on %s\n", topic);
        return;
    }

    const char* error = nullptr;
    bool ok = true;
    if (isGate) {
        const char* rawAction = doc["action"].as<const char*>();

        GateType::GateAction action;
        const bool parseSuccess = GateType::parseGateAction(rawAction, action);

        if (!parseSuccess) {
            ok = false;
            error = "INVALID_ACTION";
        } else {
            ok = barrierDevice->apply(action, error);
        }

        publishAck(
            Topics::GATE_STATE, "state",
            GateType::gateStateToString(barrierDevice->currentState()),
            cmdId,
            ok,
            error
        );
    } else if (isLed) {
        const char* rawColor = doc["color"].as<const char*>();

        LedType::LedColor color;
        const bool parseSuccess = LedType::parseLedColor(rawColor, color);

        if (!parseSuccess) {
            ok = false;
            error = "INVALID_COLOR";
        } else {
            statusLedDevice->setColor(color);
            ok = true;
            error = nullptr;
        }

        publishAck(
            Topics::LED_STATE, "color",
            LedType::ledColorToString(statusLedDevice->currentColor()),
            cmdId,
            ok,
            error
        );
    }
}
} // namespace Telemetry
