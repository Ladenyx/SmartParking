#include "wifi_portal.h"
#include <WiFiManager.h>
#include <Arduino.h>
#include "config.h"

namespace WifiPortal {
namespace {
String savedApName = Config::WIFI_AP_NAME;
unsigned long lastReconnectMs = 0;
uint8_t failedReconnectCount = 0;
}

bool connectOrStartPortal(const char* apName) {
    if (apName != nullptr && apName[0] != '\0') {
        savedApName = apName;
    }

    WiFi.mode(WIFI_STA);

    WiFiManager wm;
    wm.setConnectTimeout(Config::WIFI_CONNECT_TIMEOUT_S);
    wm.setConfigPortalTimeout(Config::WIFI_PORTAL_TIMEOUT_S);
    if (!wm.autoConnect(savedApName.c_str())) {
        Serial.print("[WiFi] failed to connect, AP name: ");
        Serial.println(savedApName);
        lastReconnectMs = millis();
        failedReconnectCount = 0;
        return false;
    }

    Serial.print("[WiFi] connected, IP: ");
    Serial.println(WiFi.localIP());
    failedReconnectCount = 0;
    return true;
}

bool isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

void loop() {
    if (isConnected()) {
        failedReconnectCount = 0;
        return;
    }

    const unsigned long now = millis();
    if (now - lastReconnectMs < Config::WIFI_RECONNECT_INTERVAL_MS) {
        return;
    }
    lastReconnectMs = now;

    if (failedReconnectCount < Config::WIFI_MAX_RECONNECT_ATTEMPTS) {
        failedReconnectCount++;
        Serial.print("[WiFi] lost connection, reconnecting (");
        Serial.print(failedReconnectCount);
        Serial.print("/");
        Serial.print(Config::WIFI_MAX_RECONNECT_ATTEMPTS);
        Serial.println(")...");
        WiFi.reconnect();
        return;
    }

    failedReconnectCount = 0;
    Serial.print("[WiFi] reconnect failed, starting config portal: ");
    Serial.println(savedApName);

    WiFiManager wm;
    wm.setConnectTimeout(Config::WIFI_CONNECT_TIMEOUT_S);
    wm.setConfigPortalTimeout(Config::WIFI_PORTAL_TIMEOUT_S);
    if (wm.startConfigPortal(savedApName.c_str())) {
        Serial.print("[WiFi] connected via portal, IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("[WiFi] config portal timeout, retrying saved Wi-Fi...");
        WiFi.mode(WIFI_STA);
        WiFi.begin();
    }
    lastReconnectMs = millis();
}
} // namespace WifiPortal
