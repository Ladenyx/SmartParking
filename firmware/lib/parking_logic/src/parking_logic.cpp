#include "parking_logic.h"
#include <cmath>
#include <cstring>

namespace ParkingLogic {
const char* slotStatusToString(SlotStatus status) {
    switch (status)
    {
    case SlotStatus::EMPTY:
        return "EMPTY";
    case SlotStatus::OCCUPIED:
        return "OCCUPIED";
    default:
        return "UNKNOWN";
    }
    return "UNKNOWN";
}

SlotStatus classifySlotStatus(bool valid
                            , float distanceCm
                            , SlotStatus previousStatus
                            , const OccupanyThresholds& thresholds) {
    if (!valid) return SlotStatus::UNKNOWN;
    if (distanceCm < thresholds.occupiedCm) return SlotStatus::OCCUPIED;
    if (distanceCm > thresholds.emptyCm) return SlotStatus::EMPTY;

    // between occupiedThresholdCm and emptyThresholdCm
    if (previousStatus == SlotStatus::UNKNOWN) { // ESP32 has just stated up
        float midPoint = (thresholds.occupiedCm + thresholds.emptyCm) * 0.5f;
        if (distanceCm < midPoint) return SlotStatus::OCCUPIED;
        else return SlotStatus::EMPTY;
    }
    
    // previousStatus = OCCUPIED | EMPTY
    return previousStatus;
}

float roundDistanceOneDecimal(float distanceCm) {
    return roundf(distanceCm * 10.0f) / 10.0f;
}

uint8_t adcToLightPercent(int adcRaw, int adcDark, int adcBright) {
    if (adcDark == adcBright) return 0;
    long percent = (static_cast<long>(adcRaw - adcDark) * 100L / static_cast<long>(adcBright - adcDark));
    
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    return static_cast<uint8_t>(percent);
}

bool shouldPublishLightChange(int currentPercent, int lastPublishedPercent, int thresholdsPercent) {
    if (lastPublishedPercent < 0
        || abs(currentPercent - lastPublishedPercent) >= thresholdsPercent
    ) {
        return true;
    }
    return false;
}

bool isValidGateAction(const char* action) {
    if (action != nullptr && (strcmp(action, "OPEN") == 0
                            || strcmp(action, "CLOSED") == 0)
                            ) {
        return true;
    }
    return false;
}

bool isValidLedColor(const char* color) {
    if (color != nullptr && (strcmp(color, "GREEN") == 0
                            || strcmp(color, "RED") == 0
                            || strcmp(color, "OFF") == 0
                            )
    ) {
        return true;
    }
    return false;
}


} // namespace ParkingLogic