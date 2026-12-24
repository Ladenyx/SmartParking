#include "wifi_portal.h"
#include <WiFiManager.h>
#include <Arduino.h>

WifiPortal::WifiPortal(const Config& config)
    : _config(config),
      _policy(ReconnectPolicy::Config{
          .retryIntervalMs = config.reconnectIntervalMs,
          .maxReconnectAttempts = config.maxReconnectAttempts
      }) {}

bool WifiPortal::connectOrStartPortal() {
    WiFi.mode(WIFI_STA);

    WiFiManager wm;
    wm.setConnectTimeout(_config.connectTimeoutS);
    wm.setConfigPortalTimeout(_config.portalTimeoutS);

    if (!wm.autoConnect(_config.apName)) {
        Serial.printf("[WiFi] failed to connect, AP name: %s\n", _config.apName);
        _policy.resetWithCooldown(millis());
        return false;
    }

    Serial.printf("[WiFi] connected, IP: %s\n", WiFi.localIP().toString().c_str());
    _policy.reset();
    return true;
}

bool WifiPortal::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

void WifiPortal::loop() {
    switch (_policy.evaluate(isConnected(), millis())) {
    case ReconnectPolicy::Action::NONE:
        return;
    case ReconnectPolicy::Action::RECONNECT:
        Serial.printf(
            "[WiFi] lost connection, reconnecting (%u/%u)...\n",
            _policy.reconnectAttempts(),
            _config.maxReconnectAttempts
        );

        WiFi.reconnect();
        return;
    case ReconnectPolicy::Action::START_FALLBACK:
        Serial.printf("[WiFi] reconnect failed, starting config portal: %s\n", _config.apName);

        WiFiManager wm;
        wm.setConnectTimeout(_config.connectTimeoutS);
        wm.setConfigPortalTimeout(_config.portalTimeoutS);

        if (wm.startConfigPortal(_config.apName)) {
            Serial.printf("[WiFi] connected via portal, IP: %s\n", WiFi.localIP().toString().c_str());
            _policy.reset();
        } else {
            Serial.println("[WiFi] config portal timeout, retrying saved Wi-Fi...");
            WiFi.mode(WIFI_STA);
            WiFi.begin();
            _policy.resetWithCooldown(millis());
        }

        return;
    }
}