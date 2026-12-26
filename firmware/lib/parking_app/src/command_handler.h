#pragma once

#include <stddef.h>
#include <stdint.h>

/// @brief Polymorphic command handler registered with CommandDispatcher.
class ICommandHandler {
public:
    ICommandHandler(const ICommandHandler&) = delete;
    ICommandHandler& operator=(const ICommandHandler&) = delete;
    virtual ~ICommandHandler() = default;

    /// @brief Return the MQTT command topic this handler subscribes to.
    virtual const char* commandTopic() const = 0;

    /// @brief Return true if this handler handles incoming messages for topic.
    virtual bool canHandle(const char* topic) const = 0;

    /// @brief Decode and execute a command payload, publishing Ack/state as needed.
    virtual void handle(const uint8_t* payload, size_t length, uint32_t nowMs) = 0;

    /// @brief Publish initial retained actuator state after MQTT connection/birth.
    virtual void publishInitialState(uint32_t nowMs) {
        (void)nowMs;
    }

protected:
    ICommandHandler() = default;
};
