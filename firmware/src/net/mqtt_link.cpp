#include "mqtt_link.h"
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "secrets.h"
#include "topics.h"

namespace MqttLink {
namespace {
WiFiClientSecure tlsClient; // kenh mang ma hoa TLS
PubSubClient mqtt(tlsClient); // client MQTT chay tren kenh TLS
MessageHandler userMessageHandler = nullptr; // luu callback nhan tin
ConnectedHandler userConnectedHandler = nullptr; // luu callback khi noi thanh cong
bool attempedOnce = false;
unsigned long lastRetryMs = 0;

void rawMqttCallback(char* topic, uint8_t* payload, unsigned int length) {
    if (userMessageHandler != nullptr) {
        userMessageHandler(topic, payload, length);
    }
}

bool tryConnect() {
    // Sinh clientId duy nhat gan MAC chip de khong trung voiw MQTTX
    String clientId = "smartparking-esp32-" + String(static_cast<uint32_t>(ESP.getEfuseMac()), HEX);

    mqtt.connect(clientId.c_str(), Secrets::MQTT_USER, Secrets::MQTT_PASS);

    if (mqtt.connected()) {
        Serial.println("[MQTT] TLS connected");

        if (userConnectedHandler != nullptr) {
            userConnectedHandler();
        }

        return true;
    }

    // Connection failed
    Serial.print("[MQTT] status code:");
    Serial.println(mqtt.state());
    return false;
}
} // namespace

void init(MessageHandler onMessage, ConnectedHandler onConnected) {
    userMessageHandler = onMessage;
    userConnectedHandler = onConnected;

    // Cau hinh TLS
    tlsClient.setCACert(Secrets::EMQX_ROOT_CA);
    mqtt.setBufferSize(512); // truoc khi connect() de tranh cat goi JSON > 256 byte
    mqtt.setServer(Secrets::MQTT_HOST, Secrets::MQTT_PORT);
    mqtt.setCallback(rawMqttCallback);
}

bool isConnected() {
    return mqtt.connected();
}

void loop() {
    if (!mqtt.connected()) {
        unsigned long now = millis();
        if (!attempedOnce || (now - lastRetryMs >= 5000)) {
            attempedOnce = true;
            lastRetryMs = now;
            tryConnect();
        }

        return;
    }

    mqtt.loop();
}

bool publishRetained(const char* topic, const char* payload) {
    if (!mqtt.connected()) return false;
    return mqtt.publish(topic, payload, true);
}

bool subscribeCmd(const char* topic) {
    if (!mqtt.connected()) return false;
    return mqtt.subscribe(topic, 1);
}



} // MqttLink namespace