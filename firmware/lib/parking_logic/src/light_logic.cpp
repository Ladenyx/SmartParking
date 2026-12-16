#include "light_logic.h"
#include <cstdlib>


namespace LightLogic {
uint8_t adcToLightPercent(int adcRaw, int adcDark, int adcBright) {
    if (adcDark == adcBright) return 0;
    long percent = (static_cast<long>(adcRaw - adcDark) * 100L / static_cast<long>(adcBright - adcDark));
    
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    return static_cast<uint8_t>(percent);
}

bool shouldPublishLightChange(int currentPercent, int lastPublishedPercent, int thresholdsPercent) {
    if (lastPublishedPercent < 0
        || std::abs(currentPercent - lastPublishedPercent) >= thresholdsPercent
    ) {
        return true;
    }
    return false;
}
} // namespace LightLogic