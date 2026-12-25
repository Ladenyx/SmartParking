#include "telemetry.h"
#include <telemetry_scheduler.h>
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
constexpr uint32_t READ_INTERVAL_MS = 500;

const UltrasonicSensor* ultrasonicDevice = nullptr;
const LightSensor* lightDevice = nullptr;
Barrier* barrierDevice = nullptr;
StatusLed* statusLedDevice = nullptr;
MqttLink* mqttDevice = nullptr;

SlotLogic::SlotStatus currentSlotStatus = SlotLogic::SlotStatus::UNKNOWN;

TelemetryScheduler slotScheduler(TelemetryScheduler::Config{
    .readIntervalMs = READ_INTERVAL_MS,
    .publishIntervalMs = Config::TELEMETRY_INTERVAL_MS
});
TelemetryScheduler lightScheduler(TelemetryScheduler::Config{
    .readIntervalMs = READ_INTERVAL_MS,
    .publishIntervalMs = Config::TELEMETRY_INTERVAL_MS
});

int lastSentLightPercent = -1;

void publishAck(
    const char* topic,
    const char* field,
    const char* value,
    const char* cmdId,
    bool ok,
    const char* error
) {
    if (!mqttDevice) {
        Serial.println("[Telemetry] MQTT device not initialized");
        return;
    }

    JsonDocument doc;
    doc["cmd_id"] = cmdId;
    doc[field] = value;
    doc["ok"] = ok;
    doc["error"] = error;
    doc["uptime_ms"] = millis();
    char payload[160];
    serializeJson(doc, payload, sizeof(payload));

    if (!mqttDevice->publishRetained(topic, payload)) {
        Serial.printf("[MQTT] Publish failed: %s\n", topic);
    }
}

void updateSlot(uint32_t now) {
    if (!ultrasonicDevice || !mqttDevice) {
        Serial.println("[Telemetry] Ultrasonic or MQTT device not initialized");
        return;
    }

    if (!slotScheduler.shouldRead(now)) return;
    slotScheduler.markRead(now);

    float cm = 0.0f;
    bool valid = ultrasonicDevice->readDistanceCm(cm);

    SlotLogic::OccupancyThresholds thresholds{
        Config::SLOT_OCCUPIED_CM,
        Config::SLOT_EMPTY_CM
    };
    SlotLogic::SlotStatus nextStatus = SlotLogic::classifySlotStatus(valid, cm, currentSlotStatus, thresholds);

    const bool statusChanged = (nextStatus != currentSlotStatus);
    if (!slotScheduler.shouldPublish(now, statusChanged)) return;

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

    if (mqttDevice->publishRetained(Topics::SLOT_STATE, payload)) {
        currentSlotStatus = nextStatus;
        slotScheduler.markPublished(now);
    }
}

void updateLight(uint32_t now) {
    if (!lightDevice || !mqttDevice) {
        Serial.println("[Telemetry] Light or MQTT device not initialized");
        return;
    }

    if (!lightScheduler.shouldRead(now)) return;
    lightScheduler.markRead(now);

    uint16_t rawAdc = lightDevice->readRawAdc();
    uint8_t percent = LightLogic::adcToLightPercent(rawAdc, Config::LDR_ADC_DARK, Config::LDR_ADC_BRIGHT);
    const bool lightChanged = LightLogic::shouldPublishLightChange(percent, lastSentLightPercent, Config::LDR_CHANGE_THRESHOLD_PCT);

    if (!lightScheduler.shouldPublish(now, lightChanged)) return;

    JsonDocument doc;
    doc["light_pct"] = percent;
    doc["uptime_ms"] = now;
    char payload[96];
    serializeJson(doc, payload, sizeof(payload));

    if (mqttDevice->publishRetained(Topics::LIGHT_STATE, payload)) {
        lightScheduler.markPublished(now);
        lastSentLightPercent = percent;
    }
}
} // namespace

void init(
    const UltrasonicSensor& ultrasonic,
    const LightSensor& light,
    Barrier& barrier,
    StatusLed& statusLed,
    MqttLink& mqtt
) {
    ultrasonicDevice = &ultrasonic;
    lightDevice = &light;
    barrierDevice = &barrier;
    statusLedDevice = &statusLed;
    mqttDevice = &mqtt;
}

void reset() {
    slotScheduler.reset();
    lightScheduler.reset();
    lastSentLightPercent = -1;
}

bool onMqttConnected() {    
    if (!barrierDevice || !statusLedDevice || !mqttDevice) {
        Serial.println("[Telemetry] Barrier, StatusLed, or MQTT device not initialized");
        return false;
    }

    if (!mqttDevice->subscribeCmd(Topics::GATE_CMD)
        || !mqttDevice->subscribeCmd(Topics::LED_CMD)
    ) {
        Serial.println("[Telemetry] Failed to subscribe to command topics");
        return false;
    }

    JsonDocument doc;
    doc["status"] = "ONLINE";
    doc["uptime_ms"] = millis();
    char payload[64];
    serializeJson(doc, payload, sizeof(payload));

    const bool published = mqttDevice->publishRetained(Topics::DEVICE_STATUS, payload);
    if (!published) {
        Serial.println("[Telemetry] Failed to publish ESP32 status");
        return false;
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

    return true;
}

void loop() {
    const uint32_t now = millis();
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
