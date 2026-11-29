#pragma once

#include <stdint.h>

namespace ParkingLogic {
enum class SlotStatus: uint8_t {
    UNKNOWN,
    EMPTY,
    OCCUPIED
};

struct OccupanyThresholds {
    float occupiedCm;
    float emptyCm;
};

constexpr OccupanyThresholds DEFAULT_THRESHOLDS {15.0f, 20.0f};


const char* slotStatusToString(SlotStatus status);
SlotStatus classifySlotStatus(bool valid
                            , float distanceCm
                            , SlotStatus previousStatus
                            , const OccupanyThresholds& thresholds = DEFAULT_THRESHOLDS);
float roundDistanceOneDecimal(float distanceCm);

}