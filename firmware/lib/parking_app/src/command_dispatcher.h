#pragma once

#include <stddef.h>
#include <stdint.h>
#include "ports.h"

/// @brief Decodes incoming gate/LED commands, drives the actuators, and publishes Ack/state messages.
class CommandDispatcher {
public:
    struct Config {
        const char* gateCmdTopic;
        const char* gateStateTopic;
        const char* ledCmdTopic;
        const char* ledStateTopic;
        const char* deviceStatusTopic;
    };

    CommandDispatcher(
        const Config& config,
        IGate& gate,
        ILed& led,
        IMqttClient& mqtt
    );

    /// @brief Decode and execute an incoming gate or LED command, publishing an Ack when cmd_id is valid.
    void handleCommand(
        const char* topic,
        const uint8_t* payload,
        size_t length,
        uint32_t nowMs
    );

    /// @brief Subscribe to command topics, publish ONLINE birth message, and publish initial gate/LED states.
    bool onConnected(uint32_t nowMs);

private:
    const Config _config;
    IGate& _gate;
    ILed& _led;
    IMqttClient& _mqtt;

    void publishGateAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs);
    void publishLedAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs);
};
