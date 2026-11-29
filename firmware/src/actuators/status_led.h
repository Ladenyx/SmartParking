#pragma once

namespace StatusLed {
void init();
bool applyColor(const char* color
                , const char*& outColor
                , const char*& outError);
const char* currentColor();
} // StatusLed namespace