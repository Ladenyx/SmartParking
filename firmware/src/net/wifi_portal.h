#pragma once

namespace WifiPortal {
bool connectOrStartPortal(const char* apName);
bool isConnected();
void loop();
}