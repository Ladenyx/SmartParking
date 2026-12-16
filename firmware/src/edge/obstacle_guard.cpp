#include "obstacle_guard.h"
#include <Arduino.h>

ObstacleGuard::ObstacleGuard(const Config& config) : _config(config) {}

void ObstacleGuard::taskEntry(void* param) {
    auto* self = static_cast<ObstacleGuard*>(param);
    self->runLoop();
}

void ObstacleGuard::startTask() {
    if (_started) {
        return;
    }

    pinMode(_config.irPin, INPUT);
    pinMode(_config.buzzerPin, OUTPUT);
    digitalWrite(_config.buzzerPin, buzzerOffLevel()); // turn off buzzer initially

    const BaseType_t created = xTaskCreatePinnedToCore(
        taskEntry,
        "obstacle_guard",
        2048,
        this,
        1,
        nullptr,
        0
    );
    if (created == pdPASS) {
        _started = true;
    }
}

uint8_t ObstacleGuard::buzzerOffLevel() const {
    return (_config.buzzerOnLevel == HIGH) ? LOW : HIGH;
}

void ObstacleGuard::runLoop() {
    constexpr uint8_t CONFIRM_SAMPLES = 3;

    bool confirmedObstacle = false;
    uint8_t confirmCount = 0;

    while (true) {
        const bool obstacleDetected = digitalRead(_config.irPin)
                                    == _config.irObstacleLevel;
        
        if (obstacleDetected != confirmedObstacle) {
            // New status that needs to be checked
            confirmCount++;
            if (confirmCount >= CONFIRM_SAMPLES) {
                confirmedObstacle = obstacleDetected;
                confirmCount = 0;

                digitalWrite(
                    _config.buzzerPin,
                    confirmedObstacle ? _config.buzzerOnLevel : buzzerOffLevel()
                );
            }
        } else {
            confirmCount = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}