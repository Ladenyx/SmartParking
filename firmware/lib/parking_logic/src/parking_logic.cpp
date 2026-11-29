#include "parking_logic.h"
#include <cmath>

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


} // namespace ParkingLogic