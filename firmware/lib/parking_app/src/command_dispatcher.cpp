#include "command_dispatcher.h"
#include <protocol_codec.h>
#include <cstring>

namespace {
bool isValidTopic(const char* topic) {
    return topic != nullptr && topic[0] != '\0';
}
} // namespace

CommandDispatcher::CommandDispatcher(
    const Config& config,
    IGate& gate,
    ILed& led,
    IMqttClient& mqtt
) : _config(config),
    _gate(gate),
    _led(led),
    _mqtt(mqtt) {}

void CommandDispatcher::handleCommand(
    const char* topic,
    const uint8_t* payload,
    size_t length,
    uint32_t nowMs
) {
    if (!isValidTopic(topic)) return;

    const bool isGate = isValidTopic(_config.gateCmdTopic)
        && std::strcmp(topic, _config.gateCmdTopic) == 0;
    const bool isLed = isValidTopic(_config.ledCmdTopic)
        && std::strcmp(topic, _config.ledCmdTopic) == 0;

    if (isGate) {
        ProtocolCodec::GateCommand cmd{};
        bool ok = false;
        const char* error = nullptr;

        switch (ProtocolCodec::decodeGateCommand(payload, length, cmd)) {
        case ProtocolCodec::DecodeStatus::INVALID_JSON:
        case ProtocolCodec::DecodeStatus::MISSING_CMD_ID:
            return;
        case ProtocolCodec::DecodeStatus::INVALID_VALUE:
            error = ProtocolCodec::ERR_INVALID_ACTION;
            break;
        case ProtocolCodec::DecodeStatus::OK:
            ok = _gate.apply(cmd.action, error);
            break;
        }

        publishGateAck(cmd.cmdId, ok, error, nowMs);
        return;
    }

    if (isLed) {
        ProtocolCodec::LedCommand cmd{};
        bool ok = false;
        const char* error = nullptr;

        switch (ProtocolCodec::decodeLedCommand(payload, length, cmd)) {
        case ProtocolCodec::DecodeStatus::INVALID_JSON:
        case ProtocolCodec::DecodeStatus::MISSING_CMD_ID:
            return;
        case ProtocolCodec::DecodeStatus::INVALID_VALUE:
            error = ProtocolCodec::ERR_INVALID_COLOR;
            break;
        case ProtocolCodec::DecodeStatus::OK:
            _led.setColor(cmd.color);
            ok = true;
            break;
        }

        publishLedAck(cmd.cmdId, ok, error, nowMs);
    }
}

bool CommandDispatcher::onConnected(uint32_t nowMs) {
    if (!isValidTopic(_config.gateCmdTopic)
        || !isValidTopic(_config.ledCmdTopic)
        || !isValidTopic(_config.deviceStatusTopic)) {
        return false;
    }

    if (!_mqtt.subscribeCmd(_config.gateCmdTopic)
        || !_mqtt.subscribeCmd(_config.ledCmdTopic)) {
        return false;
    }

    char payload[ProtocolCodec::DEVICE_STATUS_BUF_SIZE];
    if (!ProtocolCodec::encodeDeviceOnline(nowMs, payload, sizeof(payload))) {
        return false;
    }
    if (!_mqtt.publishRetained(_config.deviceStatusTopic, payload)) {
        return false;
    }

    // Best-effort initial state sync; session is already ONLINE once Birth succeeds.
    publishGateAck(nullptr, true, nullptr, nowMs);
    publishLedAck(nullptr, true, nullptr, nowMs);
    return true;
}

void CommandDispatcher::publishGateAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs) {
    if (!isValidTopic(_config.gateStateTopic)) return;

    char payload[ProtocolCodec::ACK_BUF_SIZE];
    if (!ProtocolCodec::encodeGateState(_gate.currentState(), cmdId, ok, error, nowMs, payload, sizeof(payload))) {
        return;
    }
    _mqtt.publishRetained(_config.gateStateTopic, payload);
}

void CommandDispatcher::publishLedAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs) {
    if (!isValidTopic(_config.ledStateTopic)) return;

    char payload[ProtocolCodec::ACK_BUF_SIZE];
    if (!ProtocolCodec::encodeLedState(_led.currentColor(), cmdId, ok, error, nowMs, payload, sizeof(payload))) {
        return;
    }
    _mqtt.publishRetained(_config.ledStateTopic, payload);
}
