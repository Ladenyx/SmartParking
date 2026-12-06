#pragma once
#include <Arduino.h>
#include <stdint.h>

namespace Config {
// ID 1: HC-SR04 (sẽ hiệu chỉnh lại ngưỡng khi lắp hộp 3D ở Giai đoạn 4)
constexpr uint32_t SLOT_ECHO_TIMEOUT_US = 30000;
constexpr float SLOT_MIN_VALID_CM = 2.0f;
constexpr float SLOT_MAX_VALID_CM = 400.0f;
constexpr float SLOT_OCCUPIED_CM = 15.0f; // < 15 cm -> OCCUPIED (tạm tính)
constexpr float SLOT_EMPTY_CM = 20.0f; // > 20 cm -> EMPTY (vùng trễ 5cm)
constexpr uint32_t TELEMETRY_INTERVAL_MS = 5000;

// ID 3: IR & Active Buzzer MKE-M03
constexpr uint8_t IR_OBSTACLE_LEVEL = LOW;
constexpr uint8_t BUZZER_ON_LEVEL = HIGH;

// ID 4: LDR MKE-S02
constexpr uint16_t LDR_ADC_DARK = 2388; // Che tối kín -> 0%
constexpr uint16_t LDR_ADC_BRIGHT = 0; // Sáng mạnh -> 100%
constexpr uint8_t LDR_CHANGE_THRESHOLD_PCT = 3; // Gửi sớm khi lệch >= 3%

// ID 2: Servo SG90 (nguồn +5 V Adapter, sẽ hiệu chỉnh lại khi lắp hộp 3D ở Giai đoạn 4)
constexpr uint8_t SERVO_CLOSED_ANGLE = 0; // Êm, không rít ở 0 độ
constexpr uint8_t SERVO_OPEN_ANGLE = 90;
constexpr uint16_t SERVO_MIN_PULSE_US = 500;
constexpr uint16_t SERVO_MAX_PULSE_US = 2400;

// ID 5: LED RGB WS2812B MKE-M22 (nguồn +5 V Adapter, chuẩn màu NEO_GRB + NEO_KHZ800)
constexpr uint16_t LED_COUNT = 3;
constexpr uint8_t LED_BRIGHTNESS = 60;
} // namespace Config
