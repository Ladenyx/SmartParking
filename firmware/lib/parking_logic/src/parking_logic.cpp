#include "parking_logic.h"
#include <cmath>
#include <cstring>
#include <cstdlib>

namespace ParkingLogic {
/// @brief Chuyển trạng thái của slot đỗ xe sang chuỗi ký tự
/// @param status Trạng thái của slot đỗ xe
/// @return Chuỗi ký tự tương ứng với trạng thái của slot đỗ xe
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
}

/// @brief Phân loại trạng thái của slot đỗ xe dựa trên khoảng cách đo được và các ngưỡng đã định nghĩa
/// @param valid Cho biết khoảng cách đo được có hợp lệ hay không
/// @param distanceCm Khoảng cách đo được từ cảm biến siêu âm (cm)
/// @param previousStatus Trạng thái trước đó của slot đỗ xe
/// @param thresholds Ngưỡng khoảng cách để xác định trạng thái của slot đỗ xe
/// @return Trạng thái mới của slot đỗ xe
SlotStatus classifySlotStatus(bool valid
                            , float distanceCm
                            , SlotStatus previousStatus
                            , const OccupancyThresholds& thresholds) {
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

/// @brief Chuyển đổi giá trị ADC sang phần trăm ánh sáng
/// @param adcRaw Giá trị ADC từ cảm biến ánh sáng
/// @param adcDark Giá trị ADC khi không có ánh sáng
/// @param adcBright Giá trị ADC khi có ánh sáng mạnh
/// @return Phần trăm ánh sáng
uint8_t adcToLightPercent(int adcRaw, int adcDark, int adcBright) {
    if (adcDark == adcBright) return 0;
    long percent = (static_cast<long>(adcRaw - adcDark) * 100L / static_cast<long>(adcBright - adcDark));
    
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    return static_cast<uint8_t>(percent);
}

/// @brief Kiểm tra xem có nên gửi dữ liệu ánh sáng qua MQTT hay không dựa trên sự thay đổi phần trăm ánh sáng
/// @param currentPercent Phần trăm ánh sáng hiện tại
/// @param lastPublishedPercent Phần trăm ánh sáng đã được gửi lần cuối
/// @param thresholdsPercent Ngưỡng thay đổi để gửi dữ liệu
/// @return true nếu nên gửi, false nếu không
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
                            || strcmp(action, "CLOSE") == 0)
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