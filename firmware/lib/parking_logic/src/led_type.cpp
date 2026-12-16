#include "led_type.h"
#include <cstring>

namespace LedType {
bool parseLedColor(const char* text, LedColor& outColor) {
    if (text == nullptr) return false;
    if (std::strcmp(text, "OFF") == 0) {
        outColor = LedColor::OFF;
        return true;
    }
    if (std::strcmp(text, "RED") == 0) {
        outColor = LedColor::RED;
        return true;
    }
    if (std::strcmp(text, "GREEN") == 0) {
        outColor = LedColor::GREEN;
        return true;
    }
    return false;
}

const char* ledColorToString(LedColor color) {
    switch (color) {
        case LedColor::OFF:
            return "OFF";
        case LedColor::RED:
            return "RED";
        case LedColor::GREEN:
            return "GREEN";
        default:
            return "UNKNOWN";
    }
}
} // namespace LedType