#pragma once

#include <stdint.h>

namespace LightSensor {
void init();
uint16_t readRawAdc();
uint8_t readLightPercent();
}