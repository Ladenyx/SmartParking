#pragma once

#include <stdint.h>

namespace MqttLink {
using MessageHandler = void (*)(const char* topic
                                , const uint8_t* payload
                                , unsigned int length
                                );
using ConnectedHandler = void (*)();

void init(MessageHandler onMessage, ConnectedHandler onConnected);
bool isConnected();
void loop();
bool publishRetained(const char* topic, const char* payload);
bool subscribeCmd(const char* topic);
} // namespace Mqtt Link