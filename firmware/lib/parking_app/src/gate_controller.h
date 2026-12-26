#pragma once

#include "command_handler.h"
#include "ports.h"

/// @brief Command handler for a single barrier gate (IGate).
/// @note config C-strings (cmdTopic, stateTopic), gate, and mqtt must outlive this GateController instance.
class GateController : public ICommandHandler {
public:
    struct Config {
        const char* cmdTopic;
        const char* stateTopic;
    };

    GateController(const Config& config, IGate& gate, IMqttClient& mqtt);

    GateController(const GateController&) = delete;
    GateController& operator=(const GateController&) = delete;

    const char* commandTopic() const override;
    bool canHandle(const char* topic) const override;
    void handle(const uint8_t* payload, size_t length, uint32_t nowMs) override;
    void publishInitialState(uint32_t nowMs) override;

private:
    const Config _config;
    IGate& _gate;
    IMqttClient& _mqtt;

    void publishAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs);
};
