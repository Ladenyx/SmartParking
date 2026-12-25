#pragma once

#include <stdint.h>

namespace LedType {
enum class LedColor: uint8_t {
    OFF,
    RED,
    GREEN
};

/// @brief Chuyển token màu đèn thành giá trị \ref LedColor.
/// @param text Token màu đèn theo hợp đồng giao thức.
/// @param[out] outColor Nhận màu tương ứng nếu chuyển đổi thành công.
/// @return true nếu token được hỗ trợ; false nếu không.
bool parseLedColor(const char* text, LedColor& outColor);

/// @brief Chuyển màu đèn thành token giao thức tương ứng.
/// @param color Màu cần chuyển.
/// @return Token tương ứng với color.
const char* ledColorToString(LedColor color);
} // namespace LedType