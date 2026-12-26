#include "slot_telemetry.h"
#include "topic_utils.h"
#include <protocol_codec.h>
#include <cmath>

SlotTelemetry::SlotTelemetry(
    const Config& config,
    const IDistanceSensor& distanceSensor,
    IMqttClient& mqtt
) : _config(config),
    _distanceSensor(distanceSensor),
    _mqtt(mqtt),
    _scheduler(TelemetryScheduler::Config{
        config.readIntervalMs,
        config.publishIntervalMs
    }) {}

void SlotTelemetry::loop(uint32_t nowMs) {
    if (!TopicUtils::isValidPublishTopic(_config.stateTopic)) {
        return;
    }

    if (!_scheduler.shouldRead(nowMs)) {
        return;
    }
    _scheduler.markRead(nowMs);

    float cm = 0.0f;
    const bool rawValid = _distanceSensor.readDistanceCm(cm);
    const bool valid = rawValid && std::isfinite(cm) && cm >= 0.0f;
    const SlotLogic::SlotStatus nextStatus = SlotLogic::classifySlotStatus(
        valid,
        cm,
        _hysteresisStatus,
        _config.thresholds
    );
    _hysteresisStatus = nextStatus;

    const bool statusChanged = (nextStatus != _lastPublishedStatus);
    if (!_scheduler.shouldPublish(nowMs, statusChanged)) {
        return;
    }

    char payload[ProtocolCodec::SLOT_STATE_BUF_SIZE];
    if (!ProtocolCodec::encodeSlotState(nextStatus, cm, nowMs, payload, sizeof(payload))) {
        return;
    }

    if (_mqtt.publishRetained(_config.stateTopic, payload)) {
        _lastPublishedStatus = nextStatus;
        _scheduler.markPublished(nowMs);
    }
}

void SlotTelemetry::reset() {
    _scheduler.reset();
}
