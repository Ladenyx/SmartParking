#include "telemetry.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include "parking_logic.h"
#include "sensors/light_sensor.h"
#include "sensors/ultrasonic.h"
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

void updateLight(unsigned long now) {
    if (lightFirstSent && (now - lastLightReadMs) < READ_INTERVAL_MS) {
        return;
    }
    lastLightReadMs = now;

    int percent = LightSensor::readLightPercent();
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
    // TODO (ID 2, 5)
}

void loop() {
    unsigned long now = millis();
    updateSlot(now);
    updateLight(now);
}

void handleCommand(const char* topic
                    , const uint8_t* payload
                    , unsigned int length
                    ) {
    (void)payload;
    (void)length;

    if (strcmp(topic, Topics::GATE_CMD) == 0) {
        // TODO (ID 2)
    } else if (strcmp(topic, Topics::LED_CMD) == 0) {
        // TODO (ID 5)
    }
}
} //