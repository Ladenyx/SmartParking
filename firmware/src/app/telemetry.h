#pragma once

#include <stdint.h>

class UltrasonicSensor;
class LightSensor;
class Barrier;
class StatusLed;
class MqttLink;

namespace Telemetry {
void init(
    const UltrasonicSensor& ultrasonic,
    const LightSensor& light,
    Barrier& barrier,
    StatusLed& statusLed,
    MqttLink& mqtt
);

/// @brief Đặt lại trạng thái của Telemetry, được gọi khi ESP32 kết nối lại với MQTT
void reset();

/// @brief Đồng bộ trạng thái ESP32 với Node-RED khi kết nối MQTT thành công
bool onMqttConnected();

/// @brief Hàm được gọi trong vòng lặp chính của ESP32, thực hiện việc đọc cảm biến và gửi dữ liệu qua MQTT
void loop();

/// @brief Xử lý lệnh từ MQTT
/// @param topic Chủ đề của message
/// @param payload Nội dung của message
/// @param length Độ dài của payload
void handleCommand(
    const char* topic,
    const uint8_t* payload,
    unsigned int length
);
} // namespace Telemetry