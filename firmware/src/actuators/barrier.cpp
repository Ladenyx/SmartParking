#include "barrier.h"

Barrier::Barrier(const Config& config) : _config(config), _state(GateType::GateState::CLOSED) {}

void Barrier::init() {
    _servo.attach(_config.pin, _config.minPulseUs, _config.maxPulseUs);
    _servo.write(_config.closeAngle);
}

bool Barrier::apply(GateType::GateAction action, const char*& outError) {
    outError = nullptr;

    if (!_servo.attached()) {
        outError = "SERVO_NOT_READY";
        return false;
    }

    const bool isOpen = action == GateType::GateAction::OPEN;
    const GateType::GateState nextState = isOpen ? GateType::GateState::OPEN : GateType::GateState::CLOSED;
    
    if (_state != nextState) {
        _servo.write(isOpen ? _config.openAngle : _config.closeAngle);
        _state = nextState;
    }
    return true;
}

GateType::GateState Barrier::currentState() const {
    return _state;
}