#include <unity.h>
#include <ArduinoJson.h>
#include <light_telemetry.h>
#include "../support/fakes.h"
#include <string>
#include <vector>

namespace {
using TestFakes::FakeLightSensor;
using TestFakes::FakeMqttClient;
using TestFakes::PublishedMessage;

constexpr char LIGHT_TOPIC[] = "smartparking/light/state";

LightTelemetry::Config makeDefaultConfig() {
    return LightTelemetry::Config{
        .stateTopic = LIGHT_TOPIC,
        .readIntervalMs = 500,
        .publishIntervalMs = 5000,
        .ldrAdcDark = 2000,
        .ldrAdcBright = 0,
        .changeThresholdPct = 3
    };
}
} // namespace

void setUp() {}
void tearDown() {}

void test_initial_loop_reads_and_publishes_light_state() {
    FakeLightSensor light;
    FakeMqttClient mqtt;
    LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

    lightTelemetry.loop(0);

    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[0].topic.c_str());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_UINT8(50, doc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(0u, doc["uptime_ms"].as<uint32_t>());
}

void test_respects_read_interval_between_loops() {
    FakeLightSensor light;
    FakeMqttClient mqtt;
    LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

    lightTelemetry.loop(0);
    lightTelemetry.loop(499);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    lightTelemetry.loop(500);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
}

void test_suppresses_small_delta_and_publishes_early_at_threshold() {
    FakeLightSensor light;
    light.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;
    LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

    lightTelemetry.loop(0);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    light.rawAdc = 960; // 52%, delta = 2 < 3
    lightTelemetry.loop(500);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    light.rawAdc = 940; // 53%, delta = 3 >= 3
    lightTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_INT(3, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_UINT8(53, doc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());
}

void test_periodic_publish_when_unchanged_and_shifted_baseline_after_early_publish() {
    FakeLightSensor light;
    FakeMqttClient mqtt;
    LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

    lightTelemetry.loop(0);
    lightTelemetry.loop(4500);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    lightTelemetry.loop(5000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_UINT32(5000u, doc["uptime_ms"].as<uint32_t>());

    // Also verify periodic publish at t = 6000 after an early publish at t = 1000
    FakeLightSensor light2;
    light2.rawAdc = 1000; // 50%
    FakeMqttClient mqtt2;
    LightTelemetry lightTelemetry2(makeDefaultConfig(), light2, mqtt2);

    lightTelemetry2.loop(0);
    light2.rawAdc = 800; // 60%
    lightTelemetry2.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt2.messages.size());

    lightTelemetry2.loop(5500);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt2.messages.size());

    lightTelemetry2.loop(6000);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt2.messages.size());
    doc.clear();
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt2.messages[2].payload));
    TEST_ASSERT_EQUAL_UINT8(60, doc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(6000u, doc["uptime_ms"].as<uint32_t>());
}

void test_failed_mqtt_publish_preserves_last_sent_percent_and_retries() {
    FakeLightSensor light;
    light.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;
    mqtt.publishResult = false;
    LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

    // Initial publish fails
    lightTelemetry.loop(0);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    lightTelemetry.loop(499);
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    mqtt.publishResult = true;
    lightTelemetry.loop(500);
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    // Change to 55% while next publish fails -> _lastSentPercent stays 50%
    light.rawAdc = 900;
    mqtt.failNextPublish = true;
    lightTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());
    TEST_ASSERT_FALSE(mqtt.failNextPublish);

    // Unchanged 55% retries at next readIntervalMs because _lastSentPercent was not updated
    lightTelemetry.loop(1500);
    TEST_ASSERT_EQUAL_INT(4, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[3].payload));
    TEST_ASSERT_EQUAL_UINT8(55, doc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(1500u, doc["uptime_ms"].as<uint32_t>());
}

void test_reset_forces_immediate_read_and_publish_even_with_small_delta() {
    FakeLightSensor light;
    light.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;
    LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

    lightTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    lightTelemetry.reset();
    // _scheduler.reset() clears _hasPublished/_hasRead, forcing immediate read and publish on the next loop regardless of delta.
    light.rawAdc = 980; // 51% (delta = 1 < 3)
    lightTelemetry.loop(1001);

    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(LIGHT_TOPIC, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_UINT8(51, doc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(1001u, doc["uptime_ms"].as<uint32_t>());
}

void test_millis_rollover() {
    FakeLightSensor light;
    light.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;
    LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

    lightTelemetry.loop(0xFFFFFF00u);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    light.rawAdc = 0; // 100%
    lightTelemetry.loop(0x000000F3u); // 499 ms later
    TEST_ASSERT_EQUAL_INT(1, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    lightTelemetry.loop(0x000000F4u); // 500 ms later
    TEST_ASSERT_EQUAL_INT(2, light.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_UINT8(100, doc["light_pct"].as<uint8_t>());
}

void test_null_or_empty_topic_skips_read_and_publish_safely() {
    const char* const invalidTopics[] = {
        nullptr,
        "",
        "   ",
        "smartparking/+/state",
        "smartparking/light/#"
    };
    for (const char* topic : invalidTopics) {
        FakeLightSensor light;
        FakeMqttClient mqtt;
        auto config = makeDefaultConfig();
        config.stateTopic = topic;

        LightTelemetry lightTelemetry(config, light, mqtt);
        lightTelemetry.loop(0);

        TEST_ASSERT_EQUAL_INT(0, light.readCount);
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }
}

void test_publish_interval_rollover_when_light_unchanged() {
    // 4999 ms elapsed across uint32_t rollover reads sensor without publishing
    {
        FakeLightSensor light;
        light.rawAdc = 1000; // 50%
        FakeMqttClient mqtt;
        LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

        lightTelemetry.loop(0xFFFFFE00u);
        TEST_ASSERT_EQUAL_INT(1, light.readCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        lightTelemetry.loop(0x00001187u); // 4999 ms elapsed
        TEST_ASSERT_EQUAL_INT(2, light.readCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    }

    // 5000 ms elapsed across uint32_t rollover triggers periodic publish
    {
        FakeLightSensor light;
        light.rawAdc = 1000; // 50%
        FakeMqttClient mqtt;
        LightTelemetry lightTelemetry(makeDefaultConfig(), light, mqtt);

        lightTelemetry.loop(0xFFFFFE00u);
        lightTelemetry.loop(0x00000F94u); // 4500 ms elapsed
        TEST_ASSERT_EQUAL_INT(2, light.readCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        lightTelemetry.loop(0x00001188u); // 5000 ms elapsed
        TEST_ASSERT_EQUAL_INT(3, light.readCount);
        TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
        TEST_ASSERT_EQUAL_UINT8(50, doc["light_pct"].as<uint8_t>());
        TEST_ASSERT_EQUAL_UINT32(0x00001188u, doc["uptime_ms"].as<uint32_t>());
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_initial_loop_reads_and_publishes_light_state);
    RUN_TEST(test_respects_read_interval_between_loops);
    RUN_TEST(test_suppresses_small_delta_and_publishes_early_at_threshold);
    RUN_TEST(test_periodic_publish_when_unchanged_and_shifted_baseline_after_early_publish);
    RUN_TEST(test_failed_mqtt_publish_preserves_last_sent_percent_and_retries);
    RUN_TEST(test_reset_forces_immediate_read_and_publish_even_with_small_delta);
    RUN_TEST(test_millis_rollover);
    RUN_TEST(test_null_or_empty_topic_skips_read_and_publish_safely);
    RUN_TEST(test_publish_interval_rollover_when_light_unchanged);
    return UNITY_END();
}
