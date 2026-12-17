#include "wifi_portal.h"
#include <WiFiManager.h>
#include <Arduino.h>

WifiPortal::WifiPortal(const Config& config) : _config(config) {}

bool WifiPortal::connectOrStartPortal() {
    WiFi.mode(WIFI_STA);

    WiFiManager wm;
    wm.setConnectTimeout(_config.connectTimeoutS);
    wm.setConfigPortalTimeout(_config.portalTimeoutS);
    
    if (!wm.autoConnect(_config.apName)) {
        Serial.printf("[WiFi] failed to connect, AP name: %s\n", _config.apName);
        _lastReconnectMs = millis();
        _failedReconnectCount = 0;
        return false;
    }

    Serial.printf("[WiFi] connected, IP: %s\n", WiFi.localIP().toString().c_str());
    _failedReconnectCount = 0;
    return true;
}

bool WifiPortal::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

void WifiPortal::loop() {
    if (isConnected()) {
        _failedReconnectCount = 0;
        return;
    }

    const unsigned long now = millis();
    if (now - _lastReconnectMs < _config.reconnectIntervalMs) {
        return;
    }
    _lastReconnectMs = now;

    if (_failedReconnectCount < _config.maxReconnectAttempts) {
        _failedReconnectCount++;
        Serial.printf(
            "[WiFi] lost connection, reconnecting (%d/%d)...\n",
            _failedReconnectCount,
            _config.maxReconnectAttempts
        );
        WiFi.reconnect();
        return;
    }

    _failedReconnectCount = 0;
    Serial.printf("[WiFi] reconnect failed, starting config portal: %s\n", _config.apName);

    WiFiManager wm;
    wm.setConnectTimeout(_config.connectTimeoutS);
    wm.setConfigPortalTimeout(_config.portalTimeoutS);

    if (wm.startConfigPortal(_config.apName)) {
        Serial.printf("[WiFi] connected via portal, IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.print("[WiFi] config portal timeout, retrying saved Wi-Fi...\n");
        WiFi.mode(WIFI_STA);
        WiFi.begin();
    }

    _lastReconnectMs = millis();
}