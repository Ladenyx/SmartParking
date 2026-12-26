#include <Arduino.h>
#include "edge/obstacle_guard.h"
#include "sensors/ultrasonic.h"
#include "sensors/light_sensor.h"
#include "actuators/barrier.h"
#include "actuators/status_led.h"
#include "net/wifi_portal.h"
#include "net/mqtt_link.h"
#include <telemetry_publisher.h>
#include <command_dispatcher.h>
#include <protocol_codec.h>
#include "config.h"
#include "pins.h"
#include "secrets.h"
#include "topics.h"

namespace {
ObstacleGuard::Config obstacleGuardConfig{
    .irPin = Pins::OBSTACLE_IR,
    .buzzerPin = Pins::BUZZER,
    .irObstacleLevel = Config::IR_OBSTACLE_LEVEL,
    .buzzerOnLevel = Config::BUZZER_ON_LEVEL,
    .confirmSamples = Config::IR_CONFIRM_SAMPLES,
    .pollIntervalMs = Config::IR_POLL_INTERVAL_MS
};

UltrasonicSensor::Config ultrasonicConfig{
    .triggerPin = Pins::SLOT_TRIG,
    .echoPin = Pins::SLOT_ECHO,
    .echoTimeoutUs = Config::SLOT_ECHO_TIMEOUT_US,
    .minValidCm = Config::SLOT_MIN_VALID_CM,
    .maxValidCm = Config::SLOT_MAX_VALID_CM
};

LightSensor::Config lightSensorConfig{
    .pin = Pins::LIGHT_LDR
};

Barrier::Config barrierConfig{
    .pin = Pins::GATE_SERVO,
    .closeAngle = Config::SERVO_CLOSED_ANGLE,
    .openAngle = Config::SERVO_OPEN_ANGLE,
    .minPulseUs = Config::SERVO_MIN_PULSE_US,
    .maxPulseUs = Config::SERVO_MAX_PULSE_US
};

StatusLed::Config statusLedConfig{
    .pin = Pins::STATUS_LED,
    .ledCount = Config::LED_COUNT,
    .brightness = Config::LED_BRIGHTNESS
};

WifiPortal::Config wifiPortalConfig{
    .apName = Config::WIFI_AP_NAME,
    .reconnectIntervalMs = Config::WIFI_RECONNECT_INTERVAL_MS,
    .maxReconnectAttempts = Config::WIFI_MAX_RECONNECT_ATTEMPTS,
    .connectTimeoutS = Config::WIFI_CONNECT_TIMEOUT_S,
    .portalTimeoutS = Config::WIFI_PORTAL_TIMEOUT_S
};

MqttLink::Config mqttLinkConfig{
    .host = Secrets::MQTT_HOST,
    .port = Secrets::MQTT_PORT,
    .user = Secrets::MQTT_USER,
    .password = Secrets::MQTT_PASS,
    .rootCa = Secrets::EMQX_ROOT_CA,
    .clientIdPrefix = Config::MQTT_CLIENT_ID_PREFIX,
    .willTopic = Topics::DEVICE_STATUS,
    .willPayload = ProtocolCodec::DEVICE_OFFLINE_PAYLOAD,
    .willQos = 1,
    .willRetain = true,
    .bufferSize = Config::MQTT_BUFFER_SIZE,
    .keepAliveS = Config::MQTT_KEEPALIVE_S,
    .socketTimeoutS = Config::MQTT_SOCKET_TIMEOUT_S,
    .retryIntervalMs = Config::MQTT_RETRY_INTERVAL_MS
};

ObstacleGuard obstacleGuard(obstacleGuardConfig);
UltrasonicSensor ultrasonic(ultrasonicConfig);
LightSensor lightSensor(lightSensorConfig);
Barrier barrier(barrierConfig);
StatusLed statusLed(statusLedConfig);
WifiPortal wifiPortal(wifiPortalConfig);
MqttLink mqttLink(mqttLinkConfig);

TelemetryPublisher::Config telemetryConfig{
    .slotStateTopic = Topics::SLOT_STATE,
    .lightStateTopic = Topics::LIGHT_STATE,
    .readIntervalMs = Config::TELEMETRY_READ_INTERVAL_MS,
    .publishIntervalMs = Config::TELEMETRY_INTERVAL_MS,
    .slotThresholds = SlotLogic::OccupancyThresholds{
        Config::SLOT_OCCUPIED_CM,
        Config::SLOT_EMPTY_CM
    },
    .ldrAdcDark = Config::LDR_ADC_DARK,
    .ldrAdcBright = Config::LDR_ADC_BRIGHT,
    .ldrChangeThresholdPct = Config::LDR_CHANGE_THRESHOLD_PCT
};

CommandDispatcher::Config commandConfig{
    .gateCmdTopic = Topics::GATE_CMD,
    .gateStateTopic = Topics::GATE_STATE,
    .ledCmdTopic = Topics::LED_CMD,
    .ledStateTopic = Topics::LED_STATE,
    .deviceStatusTopic = Topics::DEVICE_STATUS
};

TelemetryPublisher telemetryPublisher(telemetryConfig, ultrasonic, lightSensor, mqttLink);
CommandDispatcher commandDispatcher(commandConfig, barrier, statusLed, mqttLink);

void onMqttMessage(const char* topic, const uint8_t* payload, unsigned int length) {
    commandDispatcher.handleCommand(topic, payload, length, millis());
}

bool onMqttConnected() {
    if (!commandDispatcher.onConnected(millis())) {
        return false;
    }
    telemetryPublisher.reset();
    return true;
}
} // anonymous namespace

void setup() {
    Serial.begin(115200);

    obstacleGuard.startTask();

    ultrasonic.init();
    lightSensor.init();
    barrier.init();
    statusLed.init();

    wifiPortal.connectOrStartPortal();

    mqttLink.init(
        onMqttMessage,
        onMqttConnected
    );
}

void loop() {
    wifiPortal.loop();

    if (wifiPortal.isConnected()) {
        mqttLink.loop();

        if (mqttLink.isConnected()) {
            telemetryPublisher.loop(millis());
        }
    }
    delay(5);
}