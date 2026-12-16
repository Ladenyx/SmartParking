#include "telemetry.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include "parking_logic.h"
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

ParkingLogic::SlotStatus currentSlotStatus = ParkingLogic::SlotStatus::UNKNOWN;
bool slotFirstSent = false;
unsigned long lastSlotReadMs = 0;
unsigned long lastSlotSendMs = 0;

bool lightFirstSent = false;
int lastSentLightPercent = -1;
unsigned long lastLightReadMs = 0;
unsigned long lastLightSendMs = 0;

// Hàm gửi phản hồi qua topic MQTT sau khi ESP32 xử lý một lệnh
// field = "state":
//  value: "OPEN" hoặc "CLOSED"
// field = "color"
//  value: "OFF", "RED" hoặc "GREEN"
void publishAck(const char* topic, const char* field, const char* value,
                const char* cmdId, bool ok, const char* error) {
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

/// @brief Cập nhật trạng thái của slot đỗ xe và gửi dữ liệu qua MQTT nếu cần thiết
/// @param now Thời gian hiện tại tính bằng millis()
void updateSlot(unsigned long now) {
    if (slotFirstSent && (now - lastSlotReadMs < READ_INTERVAL_MS)) {
        return;
    }
    lastSlotReadMs = now;

    float cm = 0.0f;
    bool valid = Ultrasonic::readDistanceCm(cm);

    ParkingLogic::OccupancyThresholds thresholds{
        Config::SLOT_OCCUPIED_CM,
        Config::SLOT_EMPTY_CM
    };
    ParkingLogic::SlotStatus nextStatus = ParkingLogic::classifySlotStatus(valid, cm, currentSlotStatus, thresholds);

    bool statusChanged = (!slotFirstSent) || (nextStatus != currentSlotStatus);
    bool periodicDue = (now - lastSlotSendMs >= Config::TELEMETRY_INTERVAL_MS); // dinh ky
    if (!statusChanged && !periodicDue) {
        return;
    }

    JsonDocument doc;
    if (nextStatus == ParkingLogic::SlotStatus::UNKNOWN) {
        doc["distance_cm"] = nullptr;
    } else {
        doc["distance_cm"] = ParkingLogic::roundDistanceOneDecimal(cm);
    }
    doc["status"] = ParkingLogic::slotStatusToString(nextStatus);
    doc["uptime_ms"] = now;

    char payload[128];
    serializeJson(doc, payload, sizeof(payload));

    if (MqttLink::publishRetained(Topics::SLOT_STATE, payload)) {
        currentSlotStatus = nextStatus;
        slotFirstSent = true;
        lastSlotSendMs = now;
        Serial.printf("[ID 1 TX] %s\n", payload);
    }
}

/// @brief Cập nhật trạng thái của cảm biến ánh sáng và gửi dữ liệu qua MQTT nếu cần thiết
/// @param now Thời gian hiện tại tính bằng millis()
void updateLight(unsigned long now) {
    if (lightFirstSent && (now - lastLightReadMs) < READ_INTERVAL_MS) {
        return;
    }
    lastLightReadMs = now;

    uint16_t rawAdc = LightSensor::readRawAdc();
    uint8_t percent = ParkingLogic::adcToLightPercent(rawAdc, Config::LDR_ADC_DARK, Config::LDR_ADC_BRIGHT);
    bool changed = ParkingLogic::shouldPublishLightChange(percent, lastSentLightPercent, Config::LDR_CHANGE_THRESHOLD_PCT);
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

void reset() {
    slotFirstSent = false;
    lightFirstSent = false;
    lastSentLightPercent = -1;
}

void onMqttConnected() {
    reset();
    publishAck(Topics::GATE_STATE, "state", Barrier::currentState(),
               nullptr, true, nullptr);
    publishAck(Topics::LED_STATE, "color", StatusLed::currentColor(),
               nullptr, true, nullptr);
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

    const char* value = nullptr;
    const char* error = nullptr;
    if (isGate) {
        const char* action = doc["action"].as<const char*>();
        const bool ok = Barrier::applyAction(action, value, error);
        publishAck(Topics::GATE_STATE, "state", value, cmdId, ok, error);
    } else {
        const char* color = doc["color"].as<const char*>();
        const bool ok = StatusLed::applyColor(color, value, error);
        publishAck(Topics::LED_STATE, "color", value, cmdId, ok, error);
    }
}
} // namespace Telemetry
