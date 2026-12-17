#pragma once

#include <stdint.h>

class WifiPortal {
public:
    struct Config {
        const char* apName;
        uint32_t reconnectIntervalMs;
        uint8_t maxReconnectAttempts;
        uint16_t connectTimeoutS;
        uint16_t portalTimeoutS;
    };

    explicit WifiPortal(const Config& config);
    bool connectOrStartPortal();
    bool isConnected() const ;
    void loop();

private:
    const Config _config;
    unsigned long _lastReconnectMs = 0;
    uint8_t _failedReconnectCount = 0;
};