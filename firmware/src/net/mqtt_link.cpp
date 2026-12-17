#include "mqtt_link.h"
#include <Arduino.h>

MqttLink::MqttLink(const Config& config)
    : _config(config),
      _tlsClient(),
      _mqtt(_tlsClient) {}

void MqttLink::init(MessageHandler onMessage, ConnectedHandler onConnected) {
    _onMessage = onMessage;
    _onConnected = onConnected;

    _tlsClient.setCACert(_config.rootCa);
    _tlsClient.setHandshakeTimeout(_config.socketTimeoutS);

    _mqtt.setBufferSize(_config.bufferSize);
    _mqtt.setServer(_config.host, _config.port);
    _mqtt.setKeepAlive(_config.keepAliveS);
    _mqtt.setSocketTimeout(_config.socketTimeoutS);

    _mqtt.setCallback(
        [this] (
            char* topic,
            uint8_t* payload,
            unsigned int length
        ) {
            if (_onMessage != nullptr) {
                _onMessage(topic, payload, length);
            }
        }
    );
}

bool MqttLink::tryConnect() {
    String clientId = String(_config.clientIdPrefix) 
                    + String(static_cast<uint32_t>(ESP.getEfuseMac()), HEX);

    const bool connected = _mqtt.connect(
        clientId.c_str(),
        _config.user,
        _config.password,
        _config.willTopic,
        _config.willQos,
        _config.willRetain,
        _config.willPayload
    );
    if (!connected) {
        Serial.print("[MQTT] Connect failed, status code: ");
        Serial.println(_mqtt.state());
        return false;
    }

    if (_onConnected != nullptr && !_onConnected()) {
        _tlsClient.stop();
        return false;
    }
    
    return true;
}

bool MqttLink::isConnected() {
    return _mqtt.connected();
}

void MqttLink::loop() {
    if (!_mqtt.connected()) {
        unsigned long now = millis();
        if (!_attemptedOnce || (now - _lastRetryMs >= _config.retryIntervalMs)) {
            _attemptedOnce = true;
            tryConnect();
            _lastRetryMs = millis();
        }

        return;
    }

    _mqtt.loop();
}

bool MqttLink::publishRetained(const char* topic, const char* payload) {
    if (!_mqtt.connected()) return false;
    return _mqtt.publish(topic, payload, true);
}

bool MqttLink::subscribeCmd(const char* topic) {
    if (!_mqtt.connected()) return false;
    return _mqtt.subscribe(topic, 1);
}