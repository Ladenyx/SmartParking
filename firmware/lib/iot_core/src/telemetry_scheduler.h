#pragma once

#include <stdint.h>

class TelemetryScheduler {
public:
    struct Config {
        uint32_t readIntervalMs;
        uint32_t publishIntervalMs;
    };

    explicit TelemetryScheduler(const Config& config);

    /// @brief Return true if no read has been recorded or readIntervalMs has elapsed.
    bool shouldRead(uint32_t nowMs) const;
    /// @brief Record the timestamp of the latest sensor read.
    void markRead(uint32_t nowMs);

    /// @brief Return true if not yet published, value changed, or publishIntervalMs has elapsed.
    bool shouldPublish(uint32_t nowMs, bool valueChanged) const;
    /// @brief Record the timestamp of a successful publish.
    void markPublished(uint32_t nowMs);

    /// @brief Return true if at least one publish has been recorded since the last reset.
    bool hasPublished() const;
    /// @brief Clear read and publish baselines so the next cycle reads and publishes immediately.
    void reset();

private:
    const Config _config;
    uint32_t _lastReadMs = 0;
    uint32_t _lastPublishMs = 0;
    bool _hasRead = false;
    bool _hasPublished = false;
};