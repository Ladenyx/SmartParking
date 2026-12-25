#pragma once

#include <stdint.h>

namespace SlotLogic {
enum class SlotStatus: uint8_t {
    UNKNOWN,
    EMPTY,
    OCCUPIED
};

struct OccupancyThresholds {
    float occupiedCm;
    float emptyCm;
};

/// @brief Chuyển trạng thái của slot sang chuỗi ký tự
/// @param status Trạng thái của slot đỗ xe
/// @return Chuỗi ký tự tương ứng với trạng thái của slot
const char* slotStatusToString(SlotStatus status);

/// @brief Phân loại trạng thái của slot dựa trên khoảng cách đo được và các ngưỡng đã định nghĩa
/// @param valid Cho biết khoảng cách đo được có hợp lệ hay không
/// @param distanceCm Khoảng cách (cm)
/// @param previousStatus Trạng thái trước đó của slot
/// @param thresholds Các ngưỡng occupancy đã định nghĩa
/// @return Trạng thái mới của slot
SlotStatus classifySlotStatus(bool valid
                            , float distanceCm
                            , SlotStatus previousStatus
                            , const OccupancyThresholds& thresholds);

/// @brief Làm tròn khoảng cách đến 1 chữ số thập phân
/// @param distanceCm Khoảng cách (cm)
/// @return Khoảng cách đã được làm tròn đến 1 chữ số thập phân
float roundDistanceOneDecimal(float distanceCm);
} // namespace SlotLogic