#pragma once

#include <stdint.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ports.h>

class MqttLink : public IMqttClient {
public:
    struct Config {
        const char* host;
        uint16_t port;
        const char* user;
        const char* password;
        const char* rootCa;
        const char* clientIdPrefix;
        const char* willTopic;
        const char* willPayload;
        uint8_t willQos;
        bool willRetain;
        uint16_t bufferSize;
        uint16_t keepAliveS;
        uint16_t socketTimeoutS;
        uint32_t retryIntervalMs;
    };

    using MessageHandler = void (*)(
        const char* topic,
        const uint8_t* payload,
        unsigned int length
    );
    using ConnectedHandler = bool (*)();

    explicit MqttLink(const Config& config);
    void init(MessageHandler onMessage, ConnectedHandler onConnected);
    bool isConnected();
    void loop();
    bool publishRetained(const char* topic, const char* payload) override;
    bool subscribeCmd(const char* topic) override;

private:
    const Config _config;
    WiFiClientSecure _tlsClient;
    PubSubClient _mqtt;

    MessageHandler _onMessage = nullptr;
    ConnectedHandler _onConnected = nullptr;
    bool _attemptedOnce = false;
    unsigned long _lastRetryMs = 0;

    bool tryConnect();
};