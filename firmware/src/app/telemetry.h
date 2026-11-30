#pragma once

#include <stdint.h>

namespace Telemetry {
void reset();
void onMqttConnected();
void loop();
void handleCommand(const char* topic
                    , const uint8_t* payload
                    , unsigned int length
                    );
} // namespace Telemetry