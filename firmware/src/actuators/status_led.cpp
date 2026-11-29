#include "status_led.h"

// TODO Broooooooo (ID 5)

namespace StatusLed {
void init() {

}

bool applyColor(const char* color
                , const char*& outColor
                , const char*& outError) {
    (void)color;
    outColor = currentColor();
    outError = "NOT_IMPLEMENTED";
    return false;
}

const char* currentColor() {
    return "OFF";
}
} // StatusLed namespace