#include <Arduino.h>
#include "edge/obstacle_guard.h"
#include "sensors/ultrasonic.h"
#include "sensors/light_sensor.h"
#include "actuators/barrier.h"
#include "actuators/status_led.h"
#include "net/wifi_portal.h"
#include "net/mqtt_link.h"
#include "app/telemetry.h"
#include "config.h"
#include "pins.h"

namespace {
ObstacleGuard::Config obstacleGuardConfig {
    .irPin = Pins::OBSTACLE_IR,
    .buzzerPin = Pins::BUZZER,
    .irObstacleLevel = Config::IR_OBSTACLE_LEVEL,
    .buzzerOnLevel = Config::BUZZER_ON_LEVEL
};

UltrasonicSensor::Config ultrasonicConfig {
    .triggerPin = Pins::SLOT_TRIG,
    .echoPin = Pins::SLOT_ECHO,
    .echoTimeoutUs = Config::SLOT_ECHO_TIMEOUT_US,
    .minValidCm = Config::SLOT_MIN_VALID_CM,
    .maxValidCm = Config::SLOT_MAX_VALID_CM
};

LightSensor::Config lightSensorConfig {
    .pin = Pins::LIGHT_LDR
};

Barrier::Config barrierConfig {
    .pin = Pins::GATE_SERVO,
    .closeAngle = Config::SERVO_CLOSED_ANGLE,
    .openAngle = Config::SERVO_OPEN_ANGLE,
    .minPulseUs = Config::SERVO_MIN_PULSE_US,
    .maxPulseUs = Config::SERVO_MAX_PULSE_US
};

StatusLed::Config statusLedConfig {
    .pin = Pins::STATUS_LED,
    .ledCount = Config::LED_COUNT,
    .brightness = Config::LED_BRIGHTNESS
};

ObstacleGuard obstacleGuard(obstacleGuardConfig);
UltrasonicSensor ultrasonic(ultrasonicConfig);
LightSensor lightSensor(lightSensorConfig);
Barrier barrier(barrierConfig);
StatusLed statusLed(statusLedConfig);
} // anonymous namespace

void setup() {
  Serial.begin(115200);

  obstacleGuard.startTask();
  ultrasonic.init();
  lightSensor.init();
  barrier.init();
  statusLed.init();
  
  Telemetry::init(ultrasonic, lightSensor, barrier, statusLed);

  WifiPortal::connectOrStartPortal(Config::WIFI_AP_NAME);
  MqttLink::init(Telemetry::handleCommand, Telemetry::onMqttConnected);
}

void loop() {
  WifiPortal::loop();

  if (WifiPortal::isConnected()) {
    MqttLink::loop();

    if (MqttLink::isConnected()) {
      Telemetry::loop();
    }
  }
  delay(5);
}