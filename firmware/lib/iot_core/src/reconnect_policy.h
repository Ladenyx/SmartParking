#pragma once

#include <stdint.h>

class ReconnectPolicy {
public:
    enum class Action : uint8_t {
        NONE,
        RECONNECT,
        START_FALLBACK
    };

    struct Config {
        uint32_t retryIntervalMs;
        uint8_t maxReconnectAttempts;
    };

    explicit ReconnectPolicy(const Config& config);

    /// @brief Evaluate the current connection state and determine the next action.
    Action evaluate(bool connected, uint32_t nowMs);
    /// @brief Clear attempts and retry baseline so the next disconnect can retry immediately.
    void reset();
    /// @brief Call after a blocking fallback completes to start cooldown from completion time.
    void resetWithCooldown(uint32_t nowMs);
    /// @brief Return the number of reconnect attempts issued since the last reset.
    uint8_t reconnectAttempts() const;

private:
    const Config _config;
    uint32_t _lastActionMs = 0;
    uint8_t _reconnectAttempts = 0;
    bool _hasRetryBaseline = false;
};