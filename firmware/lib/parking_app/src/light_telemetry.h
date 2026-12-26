#pragma once

#include <stdint.h>
#include <telemetry_scheduler.h>
#include "ports.h"

/// @brief Tracks and publishes retained MQTT telemetry for a single ambient light sensor.
/// @note config.stateTopic, lightSensor, and mqtt must outlive this LightTelemetry instance.
class LightTelemetry {
public:
    struct Config {
        const char* stateTopic;
        uint32_t readIntervalMs;
        uint32_t publishIntervalMs;
        uint16_t ldrAdcDark;
        uint16_t ldrAdcBright;
        uint8_t changeThresholdPct;
    };

    LightTelemetry(
        const Config& config,
        const ILightSensor& lightSensor,
        IMqttClient& mqtt
    );

    LightTelemetry(const LightTelemetry&) = delete;
    LightTelemetry& operator=(const LightTelemetry&) = delete;

    /// @brief Poll light sensor on schedule and publish light percentage when changed or due.
    void loop(uint32_t nowMs);

    /// @brief Reset read/publish schedules and cached light percentage (e.g., on MQTT reconnect).
    void reset();

private:
    const Config _config;
    const ILightSensor& _lightSensor;
    IMqttClient& _mqtt;
    TelemetryScheduler _scheduler;
    int _lastSentPercent = -1;
};
