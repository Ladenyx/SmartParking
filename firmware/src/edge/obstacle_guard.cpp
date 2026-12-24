#include "obstacle_guard.h"
#include <debouncer.h>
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
    Debouncer<bool> debouncer(_config.confirmSamples, false);
    const TickType_t pollTicks = pdMS_TO_TICKS(_config.pollIntervalMs > 0 ? _config.pollIntervalMs : 1);

    while (true) {
        const bool obstacleDetected = digitalRead(_config.irPin) == _config.irObstacleLevel;
        const bool stateChanged = debouncer.update(obstacleDetected);

        if (stateChanged) {
            digitalWrite(
                _config.buzzerPin,
                debouncer.state() ? _config.buzzerOnLevel : buzzerOffLevel()
            );
        }

        vTaskDelay(pollTicks);
    }
}