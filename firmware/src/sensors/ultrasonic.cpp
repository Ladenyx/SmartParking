#include "ultrasonic.h"
#include <Arduino.h>
#include <stdint.h>

UltrasonicSensor::UltrasonicSensor(const Config& config) : _config(config) {}

void UltrasonicSensor::init() {
    pinMode(_config.triggerPin, OUTPUT);
    digitalWrite(_config.triggerPin, LOW);
    pinMode(_config.echoPin, INPUT);
}

bool UltrasonicSensor::readSingleCm(float& outCm) const{
    digitalWrite(_config.triggerPin, LOW);
    delayMicroseconds(2);
    digitalWrite(_config.triggerPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(_config.triggerPin, LOW);

    const uint32_t durationUs = pulseIn(_config.echoPin, HIGH, _config.echoTimeoutUs);
    if (durationUs == 0) return false;

    float cm = (durationUs * 0.0343f) / 2.0f;
    if (cm < _config.minValidCm || cm > _config.maxValidCm) {
        return false;
    }

    outCm = cm;
    return true;
}

bool UltrasonicSensor::readDistanceCm(float& outCm) const {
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
