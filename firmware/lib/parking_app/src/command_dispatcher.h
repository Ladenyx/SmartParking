#pragma once

#include <stddef.h>
#include <stdint.h>
#include "command_handler.h"
#include "ports.h"

/// @brief Routes incoming MQTT commands to registered ICommandHandler instances and coordinates session birth.
/// @note The handlers array, every ICommandHandler* element, config.deviceStatusTopic,
///       and mqtt must remain valid and outlive this CommandDispatcher instance.
class CommandDispatcher {
public:
    struct Config {
        const char* deviceStatusTopic;
    };

    /// @brief Construct a dispatcher over an external handler table and MQTT client.
    /// @note Callers must ensure handlers, all referenced handler objects,
    ///       config.deviceStatusTopic, and mqtt outlive the CommandDispatcher instance.
    CommandDispatcher(
        const Config& config,
        ICommandHandler* const* handlers,
        size_t handlerCount,
        IMqttClient& mqtt
    );

    CommandDispatcher(const CommandDispatcher&) = delete;
    CommandDispatcher& operator=(const CommandDispatcher&) = delete;

    /// @brief Dispatch an incoming command message to the first matching handler.
    void handleCommand(
        const char* topic,
        const uint8_t* payload,
        size_t length,
        uint32_t nowMs
    );

    /// @brief Subscribe to all handler command topics, publish ONLINE birth message, and sync initial states.
    bool onConnected(uint32_t nowMs);

private:
    const Config _config;
    ICommandHandler* const* const _handlers;
    const size_t _handlerCount;
    IMqttClient& _mqtt;
};
