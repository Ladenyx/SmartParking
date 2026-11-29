#include "light_sensor.h"
#include <Arduino.h>
#include "pins.h"
#include <parking_logic.h>
#include "config.h"

namespace LightSensor {
void init() {
    analogReadResolution(12); // dat do phan giai bo chuyen doi ADC la 12 bit (0 - 4095)
    analogSetPinAttenuation(Pins::LIGHT_LDR, ADC_11db); // mo dai do ~0 - 3.3V
}

uint16_t readRawAdc() {
    constexpr uint8_t SAMPLE_COUNT = 10;
    constexpr uint32_t SAMPLE_DELAY_MS = 2;

    uint32_t sum = 0;
    for (uint8_t i = 0; i < SAMPLE_COUNT; ++i) {
        sum += analogRead(Pins::LIGHT_LDR);

        if (i + 1 < SAMPLE_COUNT) {
            delay(SAMPLE_DELAY_MS);
        }
    }

    return static_cast<uint16_t>(sum / SAMPLE_COUNT);
}

uint8_t readLightPercent() {
    return ParkingLogic::adcToLightPercent(
        readRawAdc(),
        Config::LDR_ADC_DARK,
        Config::LDR_ADC_BRIGHT
    );
}
} // namespace LightSensor