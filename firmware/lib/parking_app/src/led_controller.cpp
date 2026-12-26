#include "led_controller.h"
#include "topic_utils.h"
#include <protocol_codec.h>
#include <cstring>

LedController::LedController(const Config& config, ILed& led, IMqttClient& mqtt)
    : _config(config),
      _led(led),
      _mqtt(mqtt) {}

const char* LedController::commandTopic() const {
    return TopicUtils::isValidExactTopic(_config.cmdTopic) ? _config.cmdTopic : nullptr;
}

bool LedController::canHandle(const char* topic) const {
    return TopicUtils::isValidExactTopic(_config.cmdTopic)
        && TopicUtils::isValidExactTopic(topic)
        && std::strcmp(topic, _config.cmdTopic) == 0;
}

void LedController::handle(const uint8_t* payload, size_t length, uint32_t nowMs) {
    ProtocolCodec::LedCommand cmd{};

    switch (ProtocolCodec::decodeLedCommand(payload, length, cmd)) {
    case ProtocolCodec::DecodeStatus::INVALID_JSON:
    case ProtocolCodec::DecodeStatus::MISSING_CMD_ID:
        return;
    case ProtocolCodec::DecodeStatus::INVALID_VALUE:
        publishAck(cmd.cmdId, false, ProtocolCodec::ERR_INVALID_COLOR, nowMs);
        return;
    case ProtocolCodec::DecodeStatus::OK:
        _led.setColor(cmd.color);
        publishAck(cmd.cmdId, true, nullptr, nowMs);
        return;
    }
}

void LedController::publishInitialState(uint32_t nowMs) {
    publishAck(nullptr, true, nullptr, nowMs);
}

void LedController::publishAck(const char* cmdId, bool ok, const char* error, uint32_t nowMs) {
    if (!TopicUtils::isValidPublishTopic(_config.stateTopic)) {
        return;
    }

    char payload[ProtocolCodec::ACK_BUF_SIZE];
    if (!ProtocolCodec::encodeLedState(_led.currentColor(), cmdId, ok, error, nowMs, payload, sizeof(payload))) {
        return;
    }
    _mqtt.publishRetained(_config.stateTopic, payload);
}
