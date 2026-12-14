#include "obstacle_guard.h"
#include "pins.h"
#include "config.h"
#include <Arduino.h>

namespace ObstacleGuard {
namespace {
/// @brief Lấy mức tín hiệu tắt của còi dựa trên mức tín hiệu bật được cấu hình
/// @return Mức tín hiệu tắt của còi
uint8_t buzzerOffLevel() {
    return (Config::BUZZER_ON_LEVEL == HIGH) ? LOW : HIGH;
}

/// @brief Task kiểm tra vật cản và điều khiển còi báo động
/// @param param Tham số không được sử dụng (tham số bắt buộc của xTaskCreatePinnedToCore, hiện tại chưa sử dụng)
void taskLoop(void* param) {
    (void)param;
    constexpr uint8_t CONFIRM_SAMPLES = 3;

    bool buzzerActive = false;
    bool pendingState = false;
    uint8_t confirmCount = 0;

    while (true) {
        bool obstacleDetected = digitalRead(Pins::OBSTACLE_IR) == Config::IR_OBSTACLE_LEVEL;
        
        if (obstacleDetected != buzzerActive) {
            // New status that needs to be checked

            if (obstacleDetected == pendingState) {
                confirmCount++;
            } else {
                confirmCount = 1;
                pendingState = obstacleDetected;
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
        } else {
            confirmCount = 0;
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