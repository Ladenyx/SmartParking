#pragma once

#include <stdint.h>
#include <slot_logic.h>
#include <telemetry_scheduler.h>
#include "ports.h"

/// @brief Coordinates periodic sensor reads, domain classification, encoding, and MQTT publishing.
class TelemetryPublisher {
public:
    struct Config {
        const char* slotStateTopic;
        const char* lightStateTopic;
        uint32_t readIntervalMs;
        uint32_t publishIntervalMs;
        SlotLogic::OccupancyThresholds slotThresholds;
        uint16_t ldrAdcDark;
        uint16_t ldrAdcBright;
        uint8_t ldrChangeThresholdPct;
    };

    TelemetryPublisher(
        const Config& config,
        const IDistanceSensor& distanceSensor,
        const ILightSensor& lightSensor,
        IMqttClient& mqtt
    );

    /// @brief Read sensors on schedule and publish slot/light telemetry when changed or due.
    void loop(uint32_t nowMs);

    /// @brief Reset read/publish schedules and cached light state (e.g., on MQTT reconnect).
    void reset();

private:
    const Config _config;
    const IDistanceSensor& _distanceSensor;
    const ILightSensor& _lightSensor;
    IMqttClient& _mqtt;

    TelemetryScheduler _slotScheduler;
    TelemetryScheduler _lightScheduler;
    SlotLogic::SlotStatus _currentSlotStatus = SlotLogic::SlotStatus::UNKNOWN;
    int _lastSentLightPercent = -1;

    void updateSlot(uint32_t nowMs);
    void updateLight(uint32_t nowMs);
};
