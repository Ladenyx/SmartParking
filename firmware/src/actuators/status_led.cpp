#include "status_led.h"

StatusLed::StatusLed(const Config& config)
    : _config(config),
    _pixel(
        config.ledCount,
        config.pin,
        NEO_GRB + NEO_KHZ800
    ),
    _color(LedType::LedColor::OFF)
{}

void StatusLed::init() {
    _pixel.begin();
    _pixel.setBrightness(_config.brightness);
    _pixel.clear();
    _pixel.show();
}

void StatusLed::setColor(LedType::LedColor color) {
    uint32_t rgb = 0;
    switch (color) {
        case LedType::LedColor::RED:
            rgb = _pixel.Color(255, 0, 0);
            _color = LedType::LedColor::RED;
            break;
        case LedType::LedColor::GREEN:
            rgb = _pixel.Color(0, 255, 0);
            _color = LedType::LedColor::GREEN;
            break;
        case LedType::LedColor::OFF:
            rgb = 0;
            _color = LedType::LedColor::OFF;
            break;
    }
    _pixel.fill(rgb);
    _pixel.show();
}

LedType::LedColor StatusLed::currentColor() const {
    return _color;
}