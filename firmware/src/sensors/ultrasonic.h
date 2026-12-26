#pragma once

#include <stdint.h>
#include <ports.h>

class UltrasonicSensor : public IDistanceSensor {
public:
    struct Config {
        uint8_t triggerPin;
        uint8_t echoPin;
        uint32_t echoTimeoutUs;
        float minValidCm;
        float maxValidCm;
    };

    explicit UltrasonicSensor(const Config& config);
    void init();
    bool readDistanceCm(float& outCm) const override;

private:
    const Config _config;
    
    bool readSingleCm(float& outCm) const;
};