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

    bool confirmedObstacle = false;
    uint8_t confirmCount = 0;

    while (true) {
        const bool obstacleDetected = digitalRead(Pins::OBSTACLE_IR)
                                    == Config::IR_OBSTACLE_LEVEL;
        
        if (obstacleDetected != confirmedObstacle) {
            // New status that needs to be checked
            confirmCount++;
            if (confirmCount >= CONFIRM_SAMPLES) {
                confirmedObstacle = obstacleDetected;
                confirmCount = 0;

                digitalWrite(
                    Pins::BUZZER,
                    confirmedObstacle ? Config::BUZZER_ON_LEVEL : buzzerOffLevel()
                );
                Serial.println(
                    confirmedObstacle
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