#include "gate_type.h"
#include <cstring>

namespace GateType {
bool parseGateAction(const char* text, GateAction& outAction) {
    if (text == nullptr) return false;
    if (std::strcmp(text, "OPEN") == 0) {
        outAction = GateAction::OPEN;
        return true;
    }
    if (std::strcmp(text, "CLOSE") == 0) {
        outAction = GateAction::CLOSE;
        return true;
    }
    return false;
}

const char* gateStateToString(GateState state) {
    switch (state) {
        case GateState::OPEN:
            return "OPEN";
        case GateState::CLOSED:
            return "CLOSED";
        default:
            return "UNKNOWN";
    }
}
} // namespace GateType