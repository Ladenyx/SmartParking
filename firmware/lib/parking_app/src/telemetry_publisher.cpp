#include "telemetry_publisher.h"
#include <light_logic.h>
#include <protocol_codec.h>

TelemetryPublisher::TelemetryPublisher(
    const Config& config,
    const IDistanceSensor& distanceSensor,
    const ILightSensor& lightSensor,
    IMqttClient& mqtt
) : _config(config),
    _distanceSensor(distanceSensor),
    _lightSensor(lightSensor),
    _mqtt(mqtt),
    _slotScheduler(TelemetryScheduler::Config{
        .readIntervalMs = config.readIntervalMs,
        .publishIntervalMs = config.publishIntervalMs
    }),
    _lightScheduler(TelemetryScheduler::Config{
        .readIntervalMs = config.readIntervalMs,
        .publishIntervalMs = config.publishIntervalMs
    }) {}

void TelemetryPublisher::loop(uint32_t nowMs) {
    updateSlot(nowMs);
    updateLight(nowMs);
}

void TelemetryPublisher::reset() {
    _slotScheduler.reset();
    _lightScheduler.reset();
    _lastSentLightPercent = -1;
}

void TelemetryPublisher::updateSlot(uint32_t nowMs) {
    if (_config.slotStateTopic == nullptr || _config.slotStateTopic[0] == '\0') return;
    if (!_slotScheduler.shouldRead(nowMs)) return;
    _slotScheduler.markRead(nowMs);

    float cm = 0.0f;
    const bool valid = _distanceSensor.readDistanceCm(cm);
    const SlotLogic::SlotStatus nextStatus = SlotLogic::classifySlotStatus(
        valid,
        cm,
        _currentSlotStatus,
        _config.slotThresholds
    );

    const bool statusChanged = (nextStatus != _currentSlotStatus);
    if (!_slotScheduler.shouldPublish(nowMs, statusChanged)) return;

    char payload[ProtocolCodec::SLOT_STATE_BUF_SIZE];
    if (!ProtocolCodec::encodeSlotState(nextStatus, cm, nowMs, payload, sizeof(payload))) {
        return;
    }

    if (_mqtt.publishRetained(_config.slotStateTopic, payload)) {
        _currentSlotStatus = nextStatus;
        _slotScheduler.markPublished(nowMs);
    }
}

void TelemetryPublisher::updateLight(uint32_t nowMs) {
    if (_config.lightStateTopic == nullptr || _config.lightStateTopic[0] == '\0') return;
    if (!_lightScheduler.shouldRead(nowMs)) return;
    _lightScheduler.markRead(nowMs);

    const uint16_t rawAdc = _lightSensor.readRawAdc();
    const uint8_t percent = LightLogic::adcToLightPercent(
        rawAdc,
        _config.ldrAdcDark,
        _config.ldrAdcBright
    );
    const bool lightChanged = LightLogic::shouldPublishLightChange(
        percent,
        _lastSentLightPercent,
        _config.ldrChangeThresholdPct
    );

    if (!_lightScheduler.shouldPublish(nowMs, lightChanged)) return;

    char payload[ProtocolCodec::LIGHT_STATE_BUF_SIZE];
    if (!ProtocolCodec::encodeLightState(percent, nowMs, payload, sizeof(payload))) {
        return;
    }

    if (_mqtt.publishRetained(_config.lightStateTopic, payload)) {
        _lightScheduler.markPublished(nowMs);
        _lastSentLightPercent = percent;
    }
}
