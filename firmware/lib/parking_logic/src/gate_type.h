#pragma once

#include <stdint.h>

namespace GateType {
enum class GateAction: uint8_t {
    OPEN,
    CLOSE
};

enum class GateState: uint8_t {
    OPEN,
    CLOSED
};

/// @brief Chuyển token hành động thành giá trị \ref GateAction.
/// @param text Token hành động
/// @param[out] outAction Hành động tương ứng nếu chuyển đổi thành công
/// @return true nếu token hỗ trợ, false nếu không.
bool parseGateAction(const char* text, GateAction& outAction);

/// @brief Chuyển trạng thái thành token giao thức tương ứng.
/// @param state Trạng thái cần chuyển.
/// @return Token tương ứng với state.
const char* gateStateToString(GateState state);

} // namespace GateType