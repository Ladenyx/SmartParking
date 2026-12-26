#pragma once
#include <Arduino.h>
#include <stdint.h>

namespace Config {
// ID 1: HC-SR04
constexpr uint32_t SLOT_ECHO_TIMEOUT_US = 30000;
constexpr float SLOT_MIN_VALID_CM = 2.0f;
constexpr float SLOT_MAX_VALID_CM = 400.0f;
constexpr float SLOT_OCCUPIED_CM = 10.0f;
constexpr float SLOT_EMPTY_CM = 15.0f;
constexpr uint32_t TELEMETRY_INTERVAL_MS = 5000;
constexpr uint32_t TELEMETRY_READ_INTERVAL_MS = 500;

// ID 2: Servo SG90
constexpr uint8_t SERVO_CLOSED_ANGLE = 0;
constexpr uint8_t SERVO_OPEN_ANGLE = 90;
constexpr uint16_t SERVO_MIN_PULSE_US = 500;
constexpr uint16_t SERVO_MAX_PULSE_US = 2400;

// ID 3: IR & Active Buzzer MKE-M03
constexpr uint8_t IR_OBSTACLE_LEVEL = LOW;
constexpr uint8_t BUZZER_ON_LEVEL = HIGH;
constexpr uint8_t IR_CONFIRM_SAMPLES = 3;
constexpr uint32_t IR_POLL_INTERVAL_MS = 50;

// ID 4: LDR MKE-S02
constexpr uint16_t LDR_ADC_DARK = 2388; // Che tối kín -> 0%
constexpr uint16_t LDR_ADC_BRIGHT = 0; // Sáng mạnh -> 100%
constexpr uint8_t LDR_CHANGE_THRESHOLD_PCT = 3; // Gửi sớm khi lệch >= 3%

// ID 5: LED RGB WS2812B MKE-M22 (nguồn +5 V Adapter, chuẩn màu NEO_GRB + NEO_KHZ800)
constexpr uint16_t LED_COUNT = 3;
constexpr uint8_t LED_BRIGHTNESS = 60;

// ID 6 & ID 8: Wi-Fi Captive Portal và MQTT
constexpr char WIFI_AP_NAME[] = "SmartParking-Setup";
constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = 10000;
constexpr uint8_t WIFI_MAX_RECONNECT_ATTEMPTS = 3;
constexpr uint16_t WIFI_CONNECT_TIMEOUT_S = 15;
constexpr uint16_t WIFI_PORTAL_TIMEOUT_S = 180;
constexpr uint16_t MQTT_BUFFER_SIZE = 512;
constexpr uint16_t MQTT_KEEPALIVE_S = 15;
constexpr uint16_t MQTT_SOCKET_TIMEOUT_S = 5;
constexpr uint32_t MQTT_RETRY_INTERVAL_MS = 5000;
constexpr char MQTT_CLIENT_ID_PREFIX[] = "smartparking-esp32-";

// Kiểm tra tính hợp lệ của tham số ngay lúc biên dịch
static_assert(SLOT_MIN_VALID_CM < SLOT_MAX_VALID_CM, "SLOT_MIN_VALID_CM must be less than SLOT_MAX_VALID_CM");
static_assert(SLOT_OCCUPIED_CM < SLOT_EMPTY_CM, "SLOT_OCCUPIED_CM must be less than SLOT_EMPTY_CM");
static_assert(TELEMETRY_READ_INTERVAL_MS > 0, "TELEMETRY_READ_INTERVAL_MS must be greater than 0");

static_assert(SERVO_CLOSED_ANGLE <= 180 && SERVO_OPEN_ANGLE <= 180, "Servo angles must be in the range 0..180");
static_assert(SERVO_MIN_PULSE_US < SERVO_MAX_PULSE_US, "SERVO_MIN_PULSE_US must be less than SERVO_MAX_PULSE_US");

static_assert(IR_CONFIRM_SAMPLES > 0, "IR_CONFIRM_SAMPLES must be greater than 0");
static_assert(IR_POLL_INTERVAL_MS > 0, "IR_POLL_INTERVAL_MS must be greater than 0");

static_assert(LDR_ADC_DARK != LDR_ADC_BRIGHT, "LDR_ADC_DARK must be different from LDR_ADC_BRIGHT");
static_assert(LDR_CHANGE_THRESHOLD_PCT > 0, "LDR_CHANGE_THRESHOLD_PCT must be greater than 0");

static_assert(LED_COUNT > 0, "LED_COUNT must be greater than 0");

static_assert(MQTT_BUFFER_SIZE >= 512, "MQTT_BUFFER_SIZE must be >= 512 per data contract");


} // namespace Config
