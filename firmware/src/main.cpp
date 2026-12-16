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

void setup() {
  Serial.begin(115200);
  ObstacleGuard::startTask();

  Ultrasonic::init();
  LightSensor::init();
  Barrier::init();
  StatusLed::init();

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