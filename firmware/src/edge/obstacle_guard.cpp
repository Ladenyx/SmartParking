#include "obstacle_guard.h"
#include "pins.h"
#include "config.h"
#include <Arduino.h>

namespace ObstacleGuard {
namespace {
uint8_t buzzerOffLevel() {
    return (Config::BUZZER_ON_LEVEL == HIGH) ? LOW : HIGH;
}

void taskLoop(void* param) {
    (void)param;
    constexpr uint8_t CONFIRM_SAMPLES = 3; // 3 * 50ms = 150ms

    bool buzzerActive = false;
    bool pendingState = false;
    uint8_t confirmCount = 0;

    for (;;) {
        const bool obstacleNow = (digitalRead(Pins::OBSTACLE_IR) == Config::IR_OBSTACLE_LEVEL);
        
        if (obstacleNow == buzzerActive) {
            confirmCount = 0;
        } else {
            if (obstacleNow == pendingState) {
                confirmCount++;
            } else {
                pendingState = obstacleNow;
                confirmCount = 1;
            }

            if (confirmCount >= CONFIRM_SAMPLES) {
                buzzerActive = pendingState;
                confirmCount = 0;
                digitalWrite(
                    Pins::BUZZER,
                    buzzerActive ? Config::BUZZER_ON_LEVEL : buzzerOffLevel()
                );
                Serial.println(
                    buzzerActive
                    ? "[OBSTACLE] DETECTED -> BUZZER ON"
                    : "[OBSTACLE] CLEAR -> BUZZER OFF"
                );
            }
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
}

void startTask() {
    pinMode(Pins::OBSTACLE_IR, INPUT);
    pinMode(Pins::BUZZER, OUTPUT);
    digitalWrite(Pins::BUZZER, buzzerOffLevel()); // tat coi
    xTaskCreatePinnedToCore(taskLoop, "obstacle_guard", 2048, nullptr, 1, nullptr, 0);
}
}