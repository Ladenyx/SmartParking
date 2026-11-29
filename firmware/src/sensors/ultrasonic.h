#pragma once

#include <stdint.h>

namespace Ultrasonic {
void init();
bool readDistanceCm(float& outCm);
} // Ultrasonic namespace