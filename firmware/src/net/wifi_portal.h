#pragma once

namespace WifiPortal {
bool connectOrStartPortal(const char* apName = "SmartParking-Setup");
bool isConnected();
void loop();
}