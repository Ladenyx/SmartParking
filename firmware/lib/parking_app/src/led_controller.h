#pragma once

#include "command_handler.h"
#include "ports.h"

/// @brief Command handler for a single status LED (ILed).
/// @note config C-strings (cmdTopic, stateTopic), led, and mqtt must outlive this LedController instance.
class LedController : public ICommandHandler {
public:
    struct Config {
        const char* cmdTopic;
        const char* stateTopic;
    };

    LedController(const Config& config, ILed& led, IMqttClient& mqtt);

    LedController(const LedController&) = delete;
    LedController& operator=(const LedController&) = delete;

    const char* commandTopic() const override;
    bool canHandle(const char* topic) const override;
    void handle(const uint8_t* payload, size_t length, uint32_t nowMs) override;
    void publishInitialState(uint32_t nowMs) override;

private:
    const Config _config;
    ILed& _led;
    IMqttClient& _mqtt;

    void publishAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs);
};
