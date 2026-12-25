#include "telemetry.h"
#include <telemetry_scheduler.h>
#include <Arduino.h>
#include <protocol_codec.h>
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

bool publishPayload(const char* topic, const char* payload) {
    if (!mqttDevice) {
        Serial.println("[Telemetry] MQTT device not initialized");
        return false;
    }

    if (!mqttDevice->publishRetained(topic, payload)) {
        Serial.printf("[MQTT] Publish failed: %s\n", topic);
        return false;
    }

    return true;
}

void publishGateAck(
    GateType::GateState state,
    const char* cmdId,
    bool ok,
    const char* error
) {
    char payload[ProtocolCodec::ACK_BUF_SIZE];
    if (!ProtocolCodec::encodeGateState(state, cmdId, ok, error, millis(), payload, sizeof(payload))) {
        Serial.println("[Telemetry] Failed to encode gate state");
        return;
    }

    publishPayload(Topics::GATE_STATE, payload);
}

void publishLedAck(
    LedType::LedColor color,
    const char* cmdId,
    bool ok,
    const char* error
) {
    char payload[ProtocolCodec::ACK_BUF_SIZE];
    if (!ProtocolCodec::encodeLedState(color, cmdId, ok, error, millis(), payload, sizeof(payload))) {
        Serial.println("[Telemetry] Failed to encode LED state");
        return;
    }

    publishPayload(Topics::LED_STATE, payload);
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

    char payload[ProtocolCodec::SLOT_STATE_BUF_SIZE];
    if (!ProtocolCodec::encodeSlotState(nextStatus, cm, now, payload, sizeof(payload))) {
        Serial.println("[Telemetry] Failed to encode slot state");
        return;
    }

    if (publishPayload(Topics::SLOT_STATE, payload)) {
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

    char payload[ProtocolCodec::LIGHT_STATE_BUF_SIZE];
    if (!ProtocolCodec::encodeLightState(percent, now, payload, sizeof(payload))) {
        Serial.println("[Telemetry] Failed to encode light state");
        return;
    }

    if (publishPayload(Topics::LIGHT_STATE, payload)) {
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

    char payload[ProtocolCodec::DEVICE_STATUS_BUF_SIZE];
    if (!ProtocolCodec::encodeDeviceOnline(millis(), payload, sizeof(payload))) {
        Serial.println("[Telemetry] Failed to encode ESP32 status");
        return false;
    }

    if (!publishPayload(Topics::DEVICE_STATUS, payload)) {
        return false;
    }

    reset();

    publishGateAck(barrierDevice->currentState(), nullptr, true, nullptr);
    publishLedAck(statusLedDevice->currentColor(), nullptr, true, nullptr);

    return true;
}

void loop() {
    const uint32_t now = millis();
    updateSlot(now);
    updateLight(now);
}

void handleCommand(const char* topic, const uint8_t* payload, unsigned int length) {
    if (topic == nullptr) return;

    const bool isGate = std::strcmp(topic, Topics::GATE_CMD) == 0;
    const bool isLed = std::strcmp(topic, Topics::LED_CMD) == 0;

    if (!isGate && !isLed) return;

    if (isGate) {
        if (!barrierDevice) {
            Serial.println("[Telemetry] Barrier device not initialized");
            return;
        }

        bool ok = false;
        const char* error = nullptr;
        ProtocolCodec::GateCommand cmd{};
        switch (ProtocolCodec::decodeGateCommand(payload, length, cmd)) {
        case ProtocolCodec::DecodeStatus::INVALID_JSON:
            Serial.printf("[CMD] Invalid JSON on %s\n", topic);
            return;
        case ProtocolCodec::DecodeStatus::MISSING_CMD_ID:
            Serial.printf("[CMD] Missing cmd_id on %s\n", topic);
            return;
        case ProtocolCodec::DecodeStatus::INVALID_VALUE:
            ok = false;
            error = ProtocolCodec::ERR_INVALID_ACTION;
            break;
        case ProtocolCodec::DecodeStatus::OK:
            ok = barrierDevice->apply(cmd.action, error);
            break;
        }

        publishGateAck(barrierDevice->currentState(), cmd.cmdId, ok, error);
    } else if (isLed) {
        if (!statusLedDevice) {
            Serial.println("[Telemetry] StatusLed device not initialized");
            return;
        }

        bool ok = false;
        const char* error = nullptr;
        ProtocolCodec::LedCommand cmd{};
        switch (ProtocolCodec::decodeLedCommand(payload, length, cmd)) {
        case ProtocolCodec::DecodeStatus::INVALID_JSON:
            Serial.printf("[CMD] Invalid JSON on %s\n", topic);
            return;
        case ProtocolCodec::DecodeStatus::MISSING_CMD_ID:
            Serial.printf("[CMD] Missing cmd_id on %s\n", topic);
            return;
        case ProtocolCodec::DecodeStatus::INVALID_VALUE:
            ok = false;
            error = ProtocolCodec::ERR_INVALID_COLOR;
            break;
        case ProtocolCodec::DecodeStatus::OK:
            statusLedDevice->setColor(cmd.color);
            ok = true;
            error = nullptr;
            break;
        }

        publishLedAck(statusLedDevice->currentColor(), cmd.cmdId, ok, error);
    }
}
} // namespace Telemetry
