#pragma once

#include <stdint.h>
#include <slot_logic.h>
#include <telemetry_scheduler.h>
#include "ports.h"

/// @brief Tracks and publishes retained MQTT telemetry for a single parking slot.
/// @note config.stateTopic, distanceSensor, and mqtt must outlive this SlotTelemetry instance.
class SlotTelemetry {
public:
    struct Config {
        const char* stateTopic;
        uint32_t readIntervalMs;
        uint32_t publishIntervalMs;
        SlotLogic::OccupancyThresholds thresholds;
    };

    SlotTelemetry(
        const Config& config,
        const IDistanceSensor& distanceSensor,
        IMqttClient& mqtt
    );

    SlotTelemetry(const SlotTelemetry&) = delete;
    SlotTelemetry& operator=(const SlotTelemetry&) = delete;

    /// @brief Poll distance sensor on schedule and publish slot state when changed or due.
    void loop(uint32_t nowMs);

    /// @brief Reset read/publish schedules while preserving hysteresis continuity.
    void reset();

private:
    const Config _config;
    const IDistanceSensor& _distanceSensor;
    IMqttClient& _mqtt;
    TelemetryScheduler _scheduler;
    SlotLogic::SlotStatus _hysteresisStatus = SlotLogic::SlotStatus::UNKNOWN;
    SlotLogic::SlotStatus _lastPublishedStatus = SlotLogic::SlotStatus::UNKNOWN;
};
