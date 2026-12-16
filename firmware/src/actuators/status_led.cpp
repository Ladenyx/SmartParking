#include "status_led.h"

#include <Adafruit_NeoPixel.h>
#include <cstring>
#include "config.h"
#include "pins.h"

namespace StatusLed {
    namespace {
        Adafruit_NeoPixel pixel(Config::LED_COUNT, Pins::STATUS_LED, NEO_GRB);
        const char* current = "OFF";
    }
    void init() {
        pixel.begin();
        pixel.setBrightness(Config::LED_BRIGHTNESS);
        pixel.clear();
        pixel.show();
    }

    bool applyColor(const char* color, const char*& outColor, const char*& outError) {
        outColor = current;
        outError = nullptr;
        if (color == nullptr) {
            outError = "INVALID_COLOR";
            return false;
        }

        uint32_t rgb = 0;
        if (std::strcmp(color, "RED") == 0) {
            rgb = pixel.Color(255, 0, 0);
            current = "RED";
        } else if (std::strcmp(color, "GREEN") == 0) {
            rgb = pixel.Color(0, 255, 0);
            current = "GREEN";
        }else if (std::strcmp(color, "OFF") == 0) {
            rgb = 0;
            current = "OFF";
        } else {
            outError = "INVALID_COLOR";
            return false;
        }

        pixel.fill(rgb);
        pixel.show();
        outColor = current;
        return true;
    }

    const char* currentColor() {
        return current;
    }
} // StatusLed namespace