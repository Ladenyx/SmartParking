#include "ultrasonic.h"
#include <Arduino.h>
#include <stdint.h>
#include "pins.h"
#include "config.h"


namespace Ultrasonic {
namespace {
bool readSingleCm(float& outCm) {
    digitalWrite(Pins::SLOT_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(Pins::SLOT_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(Pins::SLOT_TRIG, LOW);

    const uint32_t durationUs = pulseIn(Pins::SLOT_ECHO, HIGH, Config::SLOT_ECHO_TIMEOUT_US);
    if (durationUs == 0) return false;

    float cm = (durationUs * 0.0343f) / 2.0f;
    if (cm < Config::SLOT_MIN_VALID_CM || cm > Config::SLOT_MAX_VALID_CM) {
        return false;
    }

    outCm = cm;
    return true;
}
}

void init() {
    pinMode(Pins::SLOT_TRIG, OUTPUT);
    digitalWrite(Pins::SLOT_TRIG, LOW);
    pinMode(Pins::SLOT_ECHO, INPUT);
}

bool readDistanceCm(float& outCm) {
    constexpr uint8_t SAMPLE_COUNT = 3;
    constexpr uint32_t INTER_SAMPLE_DELAY_MS = 35;

    float sum = 0.0f;
    uint8_t validCount = 0;

    for (uint8_t i = 0; i < SAMPLE_COUNT; ++i) {
        float sampleCm = 0.0f;
        if (readSingleCm(sampleCm)) {
            sum += sampleCm;
            validCount++;
        }

        if (i + 1 < SAMPLE_COUNT) {
            delay(INTER_SAMPLE_DELAY_MS);
        }
    }

    if (validCount == 0) return false;

    outCm = sum / static_cast<float>(validCount);
    return true;
}

} // Ultrasonic namespace