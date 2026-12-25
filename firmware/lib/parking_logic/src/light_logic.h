#pragma once

#include <stdint.h>

namespace LightLogic {

/// @brief Chuyển đổi giá trị ADC sang phần trăm ánh sáng
/// @param adcRaw Giá trị ADC
/// @param adcDark Giá trị ADC khi không có ánh sáng
/// @param adcBright Giá trị ADC khi có ánh sáng mạnh
/// @return Phần trăm ánh sáng
uint8_t adcToLightPercent(int adcRaw, int adcDark, int adcBright);

/// @brief Kiểm tra xem có nên gửi dữ liệu ánh sáng hay không dựa trên sự thay đổi phần trăm ánh sáng
/// @param currentPercent Phần trăm ánh sáng hiện tại
/// @param lastPublishedPercent Phần trăm ánh sáng đã được gửi lần cuối
/// @param thresholdsPercent Ngưỡng thay đổi để gửi dữ liệu
/// @return true nếu nên gửi, false nếu không
bool shouldPublishLightChange(int currentPercent, int lastPublishedPercent, int thresholdsPercent);
} // namespace LightLogic