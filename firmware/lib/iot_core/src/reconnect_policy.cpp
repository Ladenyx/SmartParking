#include "reconnect_policy.h"

ReconnectPolicy::ReconnectPolicy(const Config& config)
    : _config(config) {
}

ReconnectPolicy::Action ReconnectPolicy::evaluate(bool connected, uint32_t nowMs) {
    if (connected) {
        reset();
        return Action::NONE;
    }

    if (_hasRetryBaseline && (nowMs - _lastActionMs) < _config.retryIntervalMs) {
        return Action::NONE;
    }

    _lastActionMs = nowMs;
    _hasRetryBaseline = true;

    if (_reconnectAttempts < _config.maxReconnectAttempts) {
        ++_reconnectAttempts;
        return Action::RECONNECT;
    }

    _reconnectAttempts = 0; // reset reconnect attempts after starting fallback
    return Action::START_FALLBACK;
}

void ReconnectPolicy::reset() {
    _reconnectAttempts = 0;
    _hasRetryBaseline = false;
}

void ReconnectPolicy::resetWithCooldown(uint32_t nowMs) {
    _lastActionMs = nowMs;
    _reconnectAttempts = 0;
    _hasRetryBaseline = true;
}

uint8_t ReconnectPolicy::reconnectAttempts() const {
    return _reconnectAttempts;
}