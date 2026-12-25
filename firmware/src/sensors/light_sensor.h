#pragma once

#include <stdint.h>

class LightSensor {
public:
    struct Config {
        uint8_t pin;
    };

    explicit LightSensor(const Config& config);
    void init();
    uint16_t readRawAdc() const;

private:
    const Config _config;
};