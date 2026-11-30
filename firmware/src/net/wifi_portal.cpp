#include "wifi_portal.h"
#include <WiFiManager.h>
#include <Arduino.h>

namespace WifiPortal {
namespace {
constexpr unsigned long RECONNECT_INTERVAL_MS = 10000;
unsigned long lastReconnectMs = 0;
}

bool connectOrStartPortal(const char* apName) {
    WiFiManager wm;
    wm.setConnectTimeout(15);
    wm.setConfigPortalTimeout(180);
    if (!wm.autoConnect(apName)) {
        Serial.print("[Wifi] failed to connect, AP name: ");
        Serial.println(apName);
        return false;
    }

    return true;
}

bool isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

void loop() {
    if (isConnected()) return;

    const unsigned long now = millis();
    if (now - lastReconnectMs >= RECONNECT_INTERVAL_MS) {
        lastReconnectMs = now;
        Serial.println("[WiFi] lost connection, reconnecting...");
        WiFi.reconnect();
    }
}
} // namespace WifiPortal