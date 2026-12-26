#include "light_telemetry.h"
#include "topic_utils.h"
#include <light_logic.h>
#include <protocol_codec.h>

LightTelemetry::LightTelemetry(
    const Config& config,
    const ILightSensor& lightSensor,
    IMqttClient& mqtt
) : _config(config),
    _lightSensor(lightSensor),
    _mqtt(mqtt),
    _scheduler(TelemetryScheduler::Config{
        config.readIntervalMs,
        config.publishIntervalMs
    }) {}

void LightTelemetry::loop(uint32_t nowMs) {
    if (!TopicUtils::isValidPublishTopic(_config.stateTopic)) {
        return;
    }

    if (!_scheduler.shouldRead(nowMs)) {
        return;
    }
    _scheduler.markRead(nowMs);

    const uint16_t rawAdc = _lightSensor.readRawAdc();
    const uint8_t percent = LightLogic::adcToLightPercent(
        rawAdc,
        _config.ldrAdcDark,
        _config.ldrAdcBright
    );
    const bool lightChanged = LightLogic::shouldPublishLightChange(
        percent,
        _lastSentPercent,
        _config.changeThresholdPct
    );

    if (!_scheduler.shouldPublish(nowMs, lightChanged)) {
        return;
    }

    char payload[ProtocolCodec::LIGHT_STATE_BUF_SIZE];
    if (!ProtocolCodec::encodeLightState(percent, nowMs, payload, sizeof(payload))) {
        return;
    }

    if (_mqtt.publishRetained(_config.stateTopic, payload)) {
        _scheduler.markPublished(nowMs);
        _lastSentPercent = percent;
    }
}

void LightTelemetry::reset() {
    _scheduler.reset();
    _lastSentPercent = -1;
}
