#pragma once

#include <stdint.h>

namespace ParkingLogic {
enum class SlotStatus: uint8_t {
    UNKNOWN,
    EMPTY,
    OCCUPIED
};

struct OccupancyThresholds {
    float occupiedCm;
    float emptyCm;
};

constexpr OccupancyThresholds DEFAULT_THRESHOLDS {15.0f, 20.0f};


const char* slotStatusToString(SlotStatus status);
SlotStatus classifySlotStatus(bool valid
                            , float distanceCm
                            , SlotStatus previousStatus
                            , const OccupancyThresholds& thresholds = DEFAULT_THRESHOLDS);
float roundDistanceOneDecimal(float distanceCm);
uint8_t adcToLightPercent(int adcRaw, int adcDark, int adcBright);
bool shouldPublishLightChange(int currentPercent, int lastPublishedPercent, int thresholdsPercent);
bool isValidGateAction(const char* action);
bool isValidLedColor(const char* color);
}