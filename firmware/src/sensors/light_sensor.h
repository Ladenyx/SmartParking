#pragma once

#include <stdint.h>
#include <ports.h>

class LightSensor : public ILightSensor {
public:
    struct Config {
        uint8_t pin;
    };

    explicit LightSensor(const Config& config);
    void init();
    uint16_t readRawAdc() const override;

private:
    const Config _config;
};