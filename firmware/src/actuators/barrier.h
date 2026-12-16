#pragma once

#include <stdint.h>
#include <gate_type.h>
#include <ESP32Servo.h>

class Barrier {
public:
    struct Config {
        uint8_t pin;
        uint8_t closeAngle;
        uint8_t openAngle;
        uint16_t minPulseUs;
        uint16_t maxPulseUs;
    };
    explicit Barrier(const Config& config);

    void init();
    bool apply(GateType::GateAction action, const char*& outError);
    GateType::GateState currentState() const;
    
private:
    const Config _config;
    GateType::GateState _state;
    Servo _servo;
};