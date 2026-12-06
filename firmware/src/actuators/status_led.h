#pragma once

#include <Adafruit_NeoPixel.h>
#include <cstring>
#include "config.h"
#include "pins.h"

namespace StatusLed {
void init();

/// @brief Xử lý lệnh đổi màu hoặc tắt đèn chỉ dẫn.
/// @param[ in ] color Màu yêu cầu: "OFF", "RED" hoặc "GREEN".
/// @param[ out ] outColor Màu sau khi xử lý, hoặc màu hiện tại nếu lệnh thất bại.
/// @param[ out ] outError Mã lỗi khi thất bại, hoặc nullptr khi thành công.
/// @return true nếu xử lý lệnh thành công, false nếu xử lý thất bại.
bool applyColor(const char* color
                , const char*& outColor
                , const char*& outError);

/// @brief Lấy màu đèn chỉ dẫn đang được firmware lưu.
/// @return Chuỗi "OFF", "RED" hoặc "GREEN".
const char* currentColor();
} // StatusLed namespace
