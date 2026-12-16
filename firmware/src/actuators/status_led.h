#pragma once

#include <stdint.h>
#include <Adafruit_NeoPixel.h>
#include <led_type.h>

class StatusLed {
public:
    struct Config {
        uint8_t pin;
        uint16_t ledCount;
        uint8_t brightness;
    };

    explicit StatusLed(const Config& config);

    void init();
    void setColor(LedType::LedColor color);
    LedType::LedColor currentColor() const;

private:
    const Config _config;
    Adafruit_NeoPixel _pixel;
    LedType::LedColor _color;
};
