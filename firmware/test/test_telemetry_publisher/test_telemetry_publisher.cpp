#include <unity.h>
#include <ArduinoJson.h>
#include <telemetry_publisher.h>
#include <cstring>
#include <string>
#include <vector>

namespace {
constexpr char SLOT_TOPIC[] = "smartparking/slot/state";
constexpr char LIGHT_TOPIC[] = "smartparking/light/state";

struct PublishedMessage {
    std::string topic;
    std::string payload;
};

class FakeDistanceSensor : public IDistanceSensor {
public:
    bool valid = true;
    float distanceCm = 45.24f;
    mutable int readCount = 0;

    bool readDistanceCm(float& outCm) const override {
        ++readCount;
        outCm = distanceCm;
        return valid;
    }
};

class FakeLightSensor : public ILightSensor {
public:
    uint16_t rawAdc = 1000;
    mutable int readCount = 0;

    uint16_t readRawAdc() const override {
        ++readCount;
        return rawAdc;
    }
};

class FakeMqttClient : public IMqttClient {
public:
    bool publishResult = true;
    bool failNextPublish = false;
    int subscribeCount = 0;
    std::vector<PublishedMessage> messages;

    bool publishRetained(const char* topic, const char* payload) override {
        messages.push_back(PublishedMessage{topic, payload});
        if (failNextPublish) {
            failNextPublish = false;
            return false;
        }
        return publishResult;
    }

    bool subscribeCmd(const char* topic) override {
        (void)topic;
        ++subscribeCount;
        return true;
    }
};

TelemetryPublisher::Config makeDefaultConfig() {
    return TelemetryPublisher::Config{
        .slotStateTopic = SLOT_TOPIC,
        .lightStateTopic = LIGHT_TOPIC,
        .readIntervalMs = 500,
        .publishIntervalMs = 5000,
        .slotThresholds = SlotLogic::OccupancyThresholds{10.0f, 15.0f},
        .ldrAdcDark = 2000,
        .ldrAdcBright = 0,
        .ldrChangeThresholdPct = 3
    };
}
} // namespace

void setUp() {}
void tearDown() {}

void test_initial_loop_reads_and_publishes_slot_and_light() {
    FakeDistanceSensor distance;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);

    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_INT(0, mqtt.subscribeCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument slotDoc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[0].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(slotDoc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("EMPTY", slotDoc["status"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.2f, slotDoc["distance_cm"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(0u, slotDoc["uptime_ms"].as<uint32_t>());

    JsonDocument lightDoc;
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(lightDoc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_UINT8(50, lightDoc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(0u, lightDoc["uptime_ms"].as<uint32_t>());
}

void test_respects_read_interval_between_loops() {
    FakeDistanceSensor distance;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);
    publisher.loop(499);
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    publisher.loop(500);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());
}

void test_publishes_early_when_slot_status_changes_and_respects_hysteresis() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    // Mid-band keeps EMPTY (hysteresis)
    distance.distanceCm = 12.0f;
    publisher.loop(500);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    // Below occupied threshold publishes immediately
    distance.distanceCm = 8.46f;
    publisher.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[2].payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.5f, doc["distance_cm"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());
}

void test_publishes_unknown_with_null_distance_when_sensor_fails() {
    FakeDistanceSensor distance;
    distance.valid = false;
    distance.distanceCm = 25.0f;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[0].topic.c_str());
    TEST_ASSERT_NOT_NULL(std::strstr(mqtt.messages[0].payload.c_str(), "\"distance_cm\":null"));
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", doc["status"].as<const char*>());
    TEST_ASSERT_TRUE(doc["distance_cm"].isNull());
}

void test_publishes_early_when_light_changes_beyond_threshold() {
    FakeDistanceSensor distance;
    FakeLightSensor light;
    light.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    light.rawAdc = 960; // 52%, delta = 2 < 3
    publisher.loop(500);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    light.rawAdc = 940; // 53%, delta = 3 >= 3
    publisher.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[2].payload));
    TEST_ASSERT_EQUAL_UINT8(53, doc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());
}

void test_periodic_publish_when_values_unchanged() {
    FakeDistanceSensor distance;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);
    publisher.loop(4500);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    publisher.loop(5000);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());

    JsonDocument slotDoc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(slotDoc, mqtt.messages[2].payload));
    TEST_ASSERT_EQUAL_UINT32(5000u, slotDoc["uptime_ms"].as<uint32_t>());

    JsonDocument lightDoc;
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[3].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(lightDoc, mqtt.messages[3].payload));
    TEST_ASSERT_EQUAL_UINT32(5000u, lightDoc["uptime_ms"].as<uint32_t>());

    // Also verify periodic publish at t = 6000 after an early publish at t = 1000
    FakeDistanceSensor distance2;
    distance2.distanceCm = 30.0f;
    FakeLightSensor light2;
    light2.rawAdc = 1000; // 50%
    FakeMqttClient mqtt2;
    TelemetryPublisher publisher2(makeDefaultConfig(), distance2, light2, mqtt2);

    publisher2.loop(0);
    distance2.distanceCm = 5.0f; // OCCUPIED
    light2.rawAdc = 800; // 60%
    publisher2.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt2.messages.size());

    publisher2.loop(5500);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt2.messages.size());

    publisher2.loop(6000);
    TEST_ASSERT_EQUAL_UINT32(6, mqtt2.messages.size());
    slotDoc.clear();
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt2.messages[4].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(slotDoc, mqtt2.messages[4].payload));
    TEST_ASSERT_EQUAL_UINT32(6000u, slotDoc["uptime_ms"].as<uint32_t>());
    lightDoc.clear();
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt2.messages[5].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(lightDoc, mqtt2.messages[5].payload));
    TEST_ASSERT_EQUAL_UINT32(6000u, lightDoc["uptime_ms"].as<uint32_t>());
}

void test_failed_mqtt_publish_retries_on_next_read_without_updating_state() {
    FakeDistanceSensor distance;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    mqtt.publishResult = false;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    publisher.loop(499);
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    mqtt.publishResult = true;
    publisher.loop(500);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[3].topic.c_str());
}

void test_reset_forces_immediate_read_and_publish() {
    FakeDistanceSensor distance;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    publisher.reset();
    publisher.loop(1001);

    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());

    JsonDocument slotDoc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(slotDoc, mqtt.messages[2].payload));
    TEST_ASSERT_EQUAL_UINT32(1001u, slotDoc["uptime_ms"].as<uint32_t>());

    JsonDocument lightDoc;
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[3].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(lightDoc, mqtt.messages[3].payload));
    TEST_ASSERT_EQUAL_UINT32(1001u, lightDoc["uptime_ms"].as<uint32_t>());
}

void test_failed_mqtt_publish_on_change_preserves_state_and_retries() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f; // EMPTY
    FakeLightSensor light;
    light.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    // Change both values while broker publish fails
    distance.distanceCm = 5.0f; // OCCUPIED
    light.rawAdc = 900; // 55%
    mqtt.publishResult = false;
    publisher.loop(500);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());

    // No read or retry before next readIntervalMs
    publisher.loop(999);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());

    // Broker recovers; unchanged values must retry because state was not committed
    mqtt.publishResult = true;
    publisher.loop(1000);
    TEST_ASSERT_EQUAL_INT(3, distance.readCount);
    TEST_ASSERT_EQUAL_INT(3, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(6, mqtt.messages.size());

    JsonDocument slotDoc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[4].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(slotDoc, mqtt.messages[4].payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", slotDoc["status"].as<const char*>());

    JsonDocument lightDoc;
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[5].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(lightDoc, mqtt.messages[5].payload));
    TEST_ASSERT_EQUAL_UINT8(55, lightDoc["light_pct"].as<uint8_t>());

    // Fail only the next publish (slot); light succeeds independently
    distance.distanceCm = 30.0f; // EMPTY
    light.rawAdc = 800; // 60%
    mqtt.failNextPublish = true;
    publisher.loop(1500);
    TEST_ASSERT_EQUAL_UINT32(8, mqtt.messages.size());
    TEST_ASSERT_FALSE(mqtt.failNextPublish);

    // At t = 2000 only slot should retry EMPTY
    publisher.loop(2000);
    TEST_ASSERT_EQUAL_UINT32(9, mqtt.messages.size());
    slotDoc.clear();
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[8].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(slotDoc, mqtt.messages[8].payload));
    TEST_ASSERT_EQUAL_STRING("EMPTY", slotDoc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(2000u, slotDoc["uptime_ms"].as<uint32_t>());
}

void test_millis_rollover() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f;
    FakeLightSensor light;
    light.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;
    TelemetryPublisher publisher(makeDefaultConfig(), distance, light, mqtt);

    publisher.loop(0xFFFFFF00u);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    distance.distanceCm = 5.0f;
    light.rawAdc = 0; // 100%
    publisher.loop(0x000000F3u); // 499 ms later
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    publisher.loop(0x000000F4u); // 500 ms later
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());
}

void test_null_or_empty_topics_skip_publish_safely() {
    FakeDistanceSensor distance;
    FakeLightSensor light;
    FakeMqttClient mqtt;
    auto config = makeDefaultConfig();
    config.slotStateTopic = nullptr;
    config.lightStateTopic = "";

    TelemetryPublisher publisher(config, distance, light, mqtt);
    publisher.loop(0);

    TEST_ASSERT_EQUAL_INT(0, distance.readCount);
    TEST_ASSERT_EQUAL_INT(0, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_initial_loop_reads_and_publishes_slot_and_light);
    RUN_TEST(test_respects_read_interval_between_loops);
    RUN_TEST(test_publishes_early_when_slot_status_changes_and_respects_hysteresis);
    RUN_TEST(test_publishes_unknown_with_null_distance_when_sensor_fails);
    RUN_TEST(test_publishes_early_when_light_changes_beyond_threshold);
    RUN_TEST(test_periodic_publish_when_values_unchanged);
    RUN_TEST(test_failed_mqtt_publish_retries_on_next_read_without_updating_state);
    RUN_TEST(test_failed_mqtt_publish_on_change_preserves_state_and_retries);
    RUN_TEST(test_reset_forces_immediate_read_and_publish);
    RUN_TEST(test_millis_rollover);
    RUN_TEST(test_null_or_empty_topics_skip_publish_safely);
    return UNITY_END();
}
