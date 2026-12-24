#pragma once

#include <stdint.h>

class ObstacleGuard {
public:
    struct Config {
        uint8_t irPin;
        uint8_t buzzerPin;
        uint8_t irObstacleLevel;
        uint8_t buzzerOnLevel;
        uint8_t confirmSamples;
        uint32_t pollIntervalMs;
    };

    explicit ObstacleGuard(const Config& config);
    void startTask();

private:
    static void taskEntry(void* param);
    void runLoop();
    uint8_t buzzerOffLevel() const;

    const Config _config;
    bool _started = false; // tránh gọi startTask() 2 lần tạo 2 task trùng
};