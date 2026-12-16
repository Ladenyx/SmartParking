#include "barrier.h"

#include <ESP32Servo.h>
#include "pins.h"
#include "config.h"
#include <cstring>

namespace Barrier {
    namespace {
        Servo servo;
        const char* state = "CLOSED";
    };
    void init() {
        servo.attach(Pins::GATE_SERVO, Config::SERVO_MIN_PULSE_US, Config::SERVO_MAX_PULSE_US);
        servo.write(Config::SERVO_CLOSED_ANGLE);
    }

    bool applyAction(const char* action, const char*& outState, const char*& outError) {
        outState = state;
        outError = nullptr;

        const bool open = action && std::strcmp(action, "OPEN") == 0;
        const bool close = action && std::strcmp(action, "CLOSE") == 0;
        if (!open && !close) {
            outError = "INVALID_ACTION";
            return false;
        }
        if (!servo.attached()) {
            outError = "SERVO_NOT_READY";
            return false;
        }

        const char* nextState = open ? "OPEN" : "CLOSED";
        if (std::strcmp(state, nextState) != 0) {
            servo.write(open ? Config::SERVO_OPEN_ANGLE : Config::SERVO_CLOSED_ANGLE);
            state = nextState;
        }
        outState = state;
        return true;
    }

    const char* currentState() {
        return state;
    }
} // Barrier namespace