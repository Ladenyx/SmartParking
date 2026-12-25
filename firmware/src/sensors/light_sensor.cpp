#include "light_sensor.h"
#include <Arduino.h>

LightSensor::LightSensor(const Config& config) : _config(config) {}

void LightSensor::init() {
    analogReadResolution(12);
    analogSetPinAttenuation(_config.pin, ADC_11db);
}

uint16_t LightSensor::readRawAdc() const {
    constexpr uint8_t SAMPLE_COUNT = 10;
    constexpr uint32_t SAMPLE_DELAY_MS = 2;

    uint32_t sum = 0;
    for (uint8_t i = 0; i < SAMPLE_COUNT; ++i) {
        sum += analogRead(_config.pin);
        if (i + 1 < SAMPLE_COUNT) {
            delay(SAMPLE_DELAY_MS);
        }
    }

    return static_cast<uint16_t>(sum / SAMPLE_COUNT);
}
