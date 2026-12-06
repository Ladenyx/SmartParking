#pragma once

#include <ESP32Servo.h>
#include "pins.h"
#include "config.h"
#include <cstring>

namespace Barrier {
    void init();

    /// @brief Xử lý lệnh mở hoặc đóng thanh chắn.
    /// @param[ in ] action Lệnh "OPEN" để mở hoặc "CLOSE" để đóng.
    /// @param[ out ] outState Trạng thái sau khi xử lý ("OPEN" hoặc "CLOSED").
    ///                     Khi có lỗi, trả về trạng thái trước khi xử lý lệnh.
    /// @param[ out ] outError Mã lỗi khi thất bại, hoặc nullptr khi thành công.
    /// @return true nếu xử lý lệnh thành công, kể cả khi thanh chắn đã ở
    ///         trạng thái yêu cầu. false nếu lệnh không hợp lệ hoặc servo chưa sẵn sàng.
    bool applyAction(const char* action
                    , const char*& outState
                    , const char*& outError);

    /// @brief Lấy trạng thái thanh chắn đang được firmware lưu.
    /// @return Chuỗi "OPEN" hoặc "CLOSED".
    const char* currentState();
} // Barrier namespace