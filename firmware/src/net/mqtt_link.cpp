#include "mqtt_link.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "secrets.h"
#include "topics.h"
#include "wifi_portal.h"
#include "config.h"

namespace MqttLink {
namespace {
constexpr char OFFLINE_MESSAGE[] = "{\"status\":\"OFFLINE\"}";
WiFiClientSecure tlsClient; // kenh mang ma hoa TLS
PubSubClient mqtt(tlsClient); // client MQTT chay tren kenh TLS
MessageHandler userMessageHandler = nullptr; // luu callback nhan tin
ConnectedHandler userConnectedHandler = nullptr; // luu callback khi noi thanh cong
bool attemptedOnce = false;
unsigned long lastRetryMs = 0;

void rawMqttCallback(char* topic, uint8_t* payload, unsigned int length) {
    if (userMessageHandler != nullptr) {
        userMessageHandler(topic, payload, length);
    }
}

bool tryConnect() {
    // Sinh clientId duy nhat gan MAC chip de khong trung voiw MQTTX
    String clientId = "smartparking-esp32-" + String(static_cast<uint32_t>(ESP.getEfuseMac()), HEX);

    if (mqtt.connect(clientId.c_str(), Secrets::MQTT_USER, Secrets::MQTT_PASS,
                    Topics::DEVICE_STATUS, 1, true, OFFLINE_MESSAGE)) { // 4 tham so cuoi cau hinh Last Will
        // subcribe topic cmd gate va led
        if (!subscribeCmd(Topics::GATE_CMD) || !subscribeCmd(Topics::LED_CMD)) {
            Serial.println("[MQTT] Subcribe failed");
            tlsClient.stop();
            return false;
        }

        JsonDocument doc;
        doc["status"] = "ONLINE";
        doc["uptime_ms"] = millis();


        char payload[64];
        serializeJson(doc, payload, sizeof(payload));
        if (!publishRetained(Topics::DEVICE_STATUS, payload)) {
            Serial.println("[MQTT] Publish ONLINE failed");
            tlsClient.stop();
            return false;
        }
        Serial.println("[MQTT] ONLINE");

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
    tlsClient.setHandshakeTimeout(Config::MQTT_SOCKET_TIMEOUT_S);

    mqtt.setBufferSize(Config::MQTT_BUFFER_SIZE); // truoc khi connect() de tranh cat goi JSON > 256 byte
    mqtt.setServer(Secrets::MQTT_HOST, Secrets::MQTT_PORT);
    mqtt.setKeepAlive(Config::MQTT_KEEPALIVE_S);
    mqtt.setSocketTimeout(Config::MQTT_SOCKET_TIMEOUT_S);
    mqtt.setCallback(rawMqttCallback);
}

bool isConnected() {
    return WifiPortal::isConnected() && mqtt.connected();
}

void loop() {
    if (!mqtt.connected()) {
        unsigned long now = millis();
        if (!attemptedOnce || (now - lastRetryMs >= Config::MQTT_RETRY_INTERVAL_MS)) {
            attemptedOnce = true;
            tryConnect();
            lastRetryMs = millis();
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