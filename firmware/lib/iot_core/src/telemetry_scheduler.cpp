#include "telemetry_scheduler.h"

TelemetryScheduler::TelemetryScheduler(const Config& config)
    : _config(config) {}

bool TelemetryScheduler::shouldRead(uint32_t nowMs) const {
    return !_hasRead || (nowMs - _lastReadMs >= _config.readIntervalMs);
}

void TelemetryScheduler::markRead(uint32_t nowMs) {
    _lastReadMs = nowMs;
    _hasRead = true;
}

bool TelemetryScheduler::shouldPublish(uint32_t nowMs, bool valueChanged) const {
    return !_hasPublished
        || valueChanged
        || (nowMs - _lastPublishMs >= _config.publishIntervalMs);
}

void TelemetryScheduler::markPublished(uint32_t nowMs) {
    _lastPublishMs = nowMs;
    _hasPublished = true;
}

bool TelemetryScheduler::hasPublished() const {
    return _hasPublished;
}

void TelemetryScheduler::reset() {
    _hasRead = false;
    _hasPublished = false;
}