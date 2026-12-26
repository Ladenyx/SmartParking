#pragma once

#include <stdint.h>
#include <gate_type.h>
#include <led_type.h>

/// @brief Abstract port for reading distance measurements in centimeters.
class IDistanceSensor {
public:
    virtual ~IDistanceSensor() = default;
    /// @brief Read a valid distance sample into outCm; return false on timeout or invalid reading.
    virtual bool readDistanceCm(float& outCm) const = 0;
};

/// @brief Abstract port for reading raw ambient light ADC samples.
class ILightSensor {
public:
    virtual ~ILightSensor() = default;
    /// @brief Return the current raw ADC reading from the light sensor.
    virtual uint16_t readRawAdc() const = 0;
};

/// @brief Abstract port for controlling and querying the parking barrier gate.
class IGate {
public:
    virtual ~IGate() = default;
    /// @brief Apply the requested gate action; on failure set outError and return false.
    virtual bool apply(GateType::GateAction action, const char*& outError) = 0;
    /// @brief Return the current gate state.
    virtual GateType::GateState currentState() const = 0;
};

/// @brief Abstract port for controlling and querying the status LED.
class ILed {
public:
    virtual ~ILed() = default;
    /// @brief Set the status LED color.
    virtual void setColor(LedType::LedColor color) = 0;
    /// @brief Return the current status LED color.
    virtual LedType::LedColor currentColor() const = 0;
};

/// @brief Abstract port for MQTT publish/subscribe operations.
class IMqttClient {
public:
    virtual ~IMqttClient() = default;
    /// @brief Publish a retained message to topic; return true on success.
    virtual bool publishRetained(const char* topic, const char* payload) = 0;
    /// @brief Subscribe to a command topic; return true on success.
    virtual bool subscribeCmd(const char* topic) = 0;
};
