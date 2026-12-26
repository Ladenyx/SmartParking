#include "gate_controller.h"
#include "topic_utils.h"
#include <protocol_codec.h>
#include <cstring>

namespace {
constexpr char DEFAULT_GATE_ERROR[] = "GATE_ERROR";

const char* normalizeGateError(bool ok, const char* error) {
    if (ok) {
        return nullptr;
    }
    return TopicUtils::isBlank(error) ? DEFAULT_GATE_ERROR : error;
}
} // namespace

GateController::GateController(const Config& config, IGate& gate, IMqttClient& mqtt)
    : _config(config),
      _gate(gate),
      _mqtt(mqtt) {}

const char* GateController::commandTopic() const {
    return TopicUtils::isValidExactTopic(_config.cmdTopic) ? _config.cmdTopic : nullptr;
}

bool GateController::canHandle(const char* topic) const {
    return TopicUtils::isValidExactTopic(_config.cmdTopic)
        && TopicUtils::isValidExactTopic(topic)
        && std::strcmp(topic, _config.cmdTopic) == 0;
}

void GateController::handle(const uint8_t* payload, size_t length, uint32_t nowMs) {
    ProtocolCodec::GateCommand cmd{};

    switch (ProtocolCodec::decodeGateCommand(payload, length, cmd)) {
    case ProtocolCodec::DecodeStatus::INVALID_JSON:
    case ProtocolCodec::DecodeStatus::MISSING_CMD_ID:
        return;
    case ProtocolCodec::DecodeStatus::INVALID_VALUE:
        publishAck(cmd.cmdId, false, ProtocolCodec::ERR_INVALID_ACTION, nowMs);
        return;
    case ProtocolCodec::DecodeStatus::OK: {
        const char* error = nullptr;
        const bool ok = _gate.apply(cmd.action, error);
        publishAck(cmd.cmdId, ok, error, nowMs);
        return;
    }
    }
}

void GateController::publishInitialState(uint32_t nowMs) {
    publishAck(nullptr, true, nullptr, nowMs);
}

void GateController::publishAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs) {
    if (!TopicUtils::isValidPublishTopic(_config.stateTopic)) {
        return;
    }

    const char* normalizedError = normalizeGateError(ok, error);
    char payload[ProtocolCodec::ACK_BUF_SIZE];
    if (!ProtocolCodec::encodeGateState(_gate.currentState(), cmdId, ok, normalizedError, nowMs, payload, sizeof(payload))) {
        return;
    }
    _mqtt.publishRetained(_config.stateTopic, payload);
}
