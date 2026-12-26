#include "command_dispatcher.h"
#include "topic_utils.h"
#include <protocol_codec.h>
#include <cstring>

CommandDispatcher::CommandDispatcher(
    const Config& config,
    ICommandHandler* const* handlers,
    size_t handlerCount,
    IMqttClient& mqtt
) : _config(config),
    _handlers(handlers),
    _handlerCount(handlerCount),
    _mqtt(mqtt) {}

void CommandDispatcher::handleCommand(
    const char* topic,
    const uint8_t* payload,
    size_t length,
    uint32_t nowMs
) {
    if ((payload == nullptr && length > 0) || !TopicUtils::isValidTopic(topic) || _handlers == nullptr) {
        return;
    }

    for (size_t i = 0; i < _handlerCount; ++i) {
        ICommandHandler* handler = _handlers[i];
        if (handler != nullptr && handler->canHandle(topic)) {
            handler->handle(payload, length, nowMs);
            return;
        }
    }
}

bool CommandDispatcher::onConnected(uint32_t nowMs) {
    if (!TopicUtils::isValidPublishTopic(_config.deviceStatusTopic)) {
        return false;
    }
    if (_handlerCount > 0 && _handlers == nullptr) {
        return false;
    }

    for (size_t i = 0; i < _handlerCount; ++i) {
        if (_handlers[i] == nullptr || !TopicUtils::isValidTopic(_handlers[i]->commandTopic())) {
            return false;
        }
        for (size_t j = 0; j < i; ++j) {
            if (std::strcmp(_handlers[i]->commandTopic(), _handlers[j]->commandTopic()) == 0) {
                return false;
            }
        }
    }

    for (size_t i = 0; i < _handlerCount; ++i) {
        if (!_mqtt.subscribeCmd(_handlers[i]->commandTopic())) {
            return false;
        }
    }

    char payload[ProtocolCodec::DEVICE_STATUS_BUF_SIZE];
    if (!ProtocolCodec::encodeDeviceOnline(nowMs, payload, sizeof(payload))) {
        return false;
    }
    if (!_mqtt.publishRetained(_config.deviceStatusTopic, payload)) {
        return false;
    }

    // Best-effort initial state sync; session is already ONLINE once Birth succeeds.
    for (size_t i = 0; i < _handlerCount; ++i) {
        _handlers[i]->publishInitialState(nowMs);
    }
    return true;
}
