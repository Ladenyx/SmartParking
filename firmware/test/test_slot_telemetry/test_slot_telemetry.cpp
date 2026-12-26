#include <unity.h>
#include <ArduinoJson.h>
#include <slot_telemetry.h>
#include "../support/fakes.h"
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace {
using TestFakes::FakeDistanceSensor;
using TestFakes::FakeMqttClient;
using TestFakes::PublishedMessage;

constexpr char SLOT_TOPIC[] = "smartparking/slot/state";

SlotTelemetry::Config makeDefaultConfig() {
    return SlotTelemetry::Config{
        .stateTopic = SLOT_TOPIC,
        .readIntervalMs = 500,
        .publishIntervalMs = 5000,
        .thresholds = SlotLogic::OccupancyThresholds{10.0f, 15.0f}
    };
}
} // namespace

void setUp() {}
void tearDown() {}

void test_initial_loop_reads_and_publishes_slot_state() {
    FakeDistanceSensor distance;
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0);

    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[0].topic.c_str());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("EMPTY", doc["status"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.2f, doc["distance_cm"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(0u, doc["uptime_ms"].as<uint32_t>());
}

void test_respects_read_interval_between_loops() {
    FakeDistanceSensor distance;
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0);
    slotTelemetry.loop(499);
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    slotTelemetry.loop(500);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
}

void test_publishes_early_on_status_change_and_respects_hysteresis() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f;
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    // Mid-band keeps EMPTY (hysteresis) without early publish
    distance.distanceCm = 12.0f;
    slotTelemetry.loop(500);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    // Below occupied threshold publishes immediately
    distance.distanceCm = 8.46f;
    slotTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.5f, doc["distance_cm"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());
}

void test_publishes_unknown_with_null_distance_when_sensor_fails() {
    FakeDistanceSensor distance;
    distance.valid = false;
    distance.distanceCm = 25.0f;
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[0].topic.c_str());
    TEST_ASSERT_NOT_NULL(std::strstr(mqtt.messages[0].payload.c_str(), "\"distance_cm\":null"));
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", doc["status"].as<const char*>());
    TEST_ASSERT_TRUE(doc["distance_cm"].isNull());
}

void test_periodic_publish_when_unchanged_and_shifted_baseline_after_early_publish() {
    FakeDistanceSensor distance;
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0);
    slotTelemetry.loop(4500);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    slotTelemetry.loop(5000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_UINT32(5000u, doc["uptime_ms"].as<uint32_t>());

    // Also verify periodic publish at t = 6000 after an early publish at t = 1000
    FakeDistanceSensor distance2;
    distance2.distanceCm = 30.0f;
    FakeMqttClient mqtt2;
    SlotTelemetry slotTelemetry2(makeDefaultConfig(), distance2, mqtt2);

    slotTelemetry2.loop(0);
    distance2.distanceCm = 5.0f; // OCCUPIED
    slotTelemetry2.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt2.messages.size());

    slotTelemetry2.loop(5500);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt2.messages.size());

    slotTelemetry2.loop(6000);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt2.messages.size());
    doc.clear();
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt2.messages[2].payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(6000u, doc["uptime_ms"].as<uint32_t>());
}

void test_failed_mqtt_publish_preserves_status_and_retries_on_next_read() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f; // EMPTY
    FakeMqttClient mqtt;
    mqtt.publishResult = false;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    // Initial publish fails
    slotTelemetry.loop(0);
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    slotTelemetry.loop(499);
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    mqtt.publishResult = true;
    slotTelemetry.loop(500);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    // Change to OCCUPIED while next publish fails -> _currentStatus remains EMPTY
    distance.distanceCm = 5.0f;
    mqtt.failNextPublish = true;
    slotTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());
    TEST_ASSERT_FALSE(mqtt.failNextPublish);

    // No retry before next readIntervalMs
    slotTelemetry.loop(1499);
    TEST_ASSERT_EQUAL_INT(3, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());

    // Same OCCUPIED reading retries because previous publish did not commit _currentStatus
    slotTelemetry.loop(1500);
    TEST_ASSERT_EQUAL_INT(4, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[3].payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(1500u, doc["uptime_ms"].as<uint32_t>());
}

void test_reset_forces_immediate_read_and_publish_while_preserving_hysteresis() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f; // EMPTY
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    slotTelemetry.reset();
    // Mid-band below midpoint (12.5): stays EMPTY only if _currentStatus was preserved
    distance.distanceCm = 11.0f;
    slotTelemetry.loop(1001);

    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(SLOT_TOPIC, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_STRING("EMPTY", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(1001u, doc["uptime_ms"].as<uint32_t>());
}

void test_millis_rollover() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f;
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0xFFFFFF00u);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    distance.distanceCm = 5.0f;
    slotTelemetry.loop(0x000000F3u); // 499 ms later
    TEST_ASSERT_EQUAL_INT(1, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    slotTelemetry.loop(0x000000F4u); // 500 ms later
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
}

void test_null_or_empty_topic_skips_read_and_publish_safely() {
    const char* const invalidTopics[] = {
        nullptr,
        "",
        "   ",
        "smartparking/+/state",
        "smartparking/slot/#"
    };
    for (const char* topic : invalidTopics) {
        FakeDistanceSensor distance;
        FakeMqttClient mqtt;
        auto config = makeDefaultConfig();
        config.stateTopic = topic;

        SlotTelemetry slotTelemetry(config, distance, mqtt);
        slotTelemetry.loop(0);

        TEST_ASSERT_EQUAL_INT(0, distance.readCount);
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }
}

void test_publish_interval_rollover_when_status_unchanged() {
    // 4999 ms elapsed across uint32_t rollover reads sensor without publishing
    {
        FakeDistanceSensor distance;
        distance.distanceCm = 30.0f; // EMPTY
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0xFFFFFE00u);
        TEST_ASSERT_EQUAL_INT(1, distance.readCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        slotTelemetry.loop(0x00001187u); // 4999 ms elapsed
        TEST_ASSERT_EQUAL_INT(2, distance.readCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    }

    // 5000 ms elapsed across uint32_t rollover triggers periodic publish
    {
        FakeDistanceSensor distance;
        distance.distanceCm = 30.0f; // EMPTY
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0xFFFFFE00u);
        slotTelemetry.loop(0x00000F94u); // 4500 ms elapsed
        TEST_ASSERT_EQUAL_INT(2, distance.readCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        slotTelemetry.loop(0x00001188u); // 5000 ms elapsed
        TEST_ASSERT_EQUAL_INT(3, distance.readCount);
        TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
        TEST_ASSERT_EQUAL_STRING("EMPTY", doc["status"].as<const char*>());
        TEST_ASSERT_EQUAL_UINT32(0x00001188u, doc["uptime_ms"].as<uint32_t>());
    }
}

void test_hysteresis_return_path_occupied_to_empty() {
    FakeDistanceSensor distance;
    distance.distanceCm = 5.0f; // OCCUPIED
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    // Mid-band above midpoint (12.5) stays OCCUPIED without early publish
    distance.distanceCm = 13.0f;
    slotTelemetry.loop(500);
    TEST_ASSERT_EQUAL_INT(2, distance.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    // Above emptyCm (15.0) publishes EMPTY immediately
    distance.distanceCm = 16.0f;
    slotTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_STRING("EMPTY", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());
}

void test_recovery_from_unknown_to_empty_and_occupied() {
    const struct {
        float recoveredCm;
        const char* expectedStatus;
    } cases[] = {
        {30.0f, "EMPTY"},
        {12.0f, "OCCUPIED"},
        {13.0f, "EMPTY"}
    };

    for (const auto& tc : cases) {
        FakeDistanceSensor distance;
        distance.valid = false;
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING("UNKNOWN", doc["status"].as<const char*>());

        distance.valid = true;
        distance.distanceCm = tc.recoveredCm;
        slotTelemetry.loop(500);
        TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

        doc.clear();
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
        TEST_ASSERT_EQUAL_STRING(tc.expectedStatus, doc["status"].as<const char*>());
        TEST_ASSERT_EQUAL_UINT32(500u, doc["uptime_ms"].as<uint32_t>());
    }
}

void test_failed_publish_then_hysteresis_drift_retries_new_status() {
    FakeDistanceSensor distance;
    distance.distanceCm = 30.0f; // EMPTY
    FakeMqttClient mqtt;
    SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

    slotTelemetry.loop(0);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    // Enter OCCUPIED while publish fails: _hysteresisStatus becomes OCCUPIED, _lastPublishedStatus stays EMPTY
    distance.distanceCm = 5.0f;
    mqtt.failNextPublish = true;
    slotTelemetry.loop(500);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());
    TEST_ASSERT_FALSE(mqtt.failNextPublish);

    // Drift to 13.0f (hysteresis band above midpoint 12.5): stays OCCUPIED and retries publish
    distance.distanceCm = 13.0f;
    slotTelemetry.loop(1000);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[2].payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());
}

void test_invalid_float_readings_publish_unknown_with_null_distance() {
    const float badDistances[] = {
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
        -0.001f,
        -1.0f
    };

    for (float badCm : badDistances) {
        FakeDistanceSensor distance;
        distance.valid = true;
        distance.distanceCm = badCm;
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0);
        TEST_ASSERT_EQUAL_INT(1, distance.readCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING("UNKNOWN", doc["status"].as<const char*>());
        TEST_ASSERT_TRUE(doc["distance_cm"].isNull());
    }
}

void test_exact_float_and_threshold_boundaries() {
    // 0.0f and -0.0f are finite and >= 0.0f -> OCCUPIED with distance_cm = 0
    const float zeroReadings[] = {0.0f, -0.0f};
    for (float reading : zeroReadings) {
        FakeDistanceSensor distance;
        distance.distanceCm = reading;
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, doc["distance_cm"].as<float>());
    }

    // From UNKNOWN: 10.0f -> OCCUPIED, 12.5f (midpoint) -> EMPTY, 15.0f -> EMPTY
    const struct {
        float cm;
        const char* expected;
    } initialBoundaries[] = {
        {10.0f, "OCCUPIED"},
        {12.5f, "EMPTY"},
        {15.0f, "EMPTY"}
    };
    for (const auto& tc : initialBoundaries) {
        FakeDistanceSensor distance;
        distance.distanceCm = tc.cm;
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING(tc.expected, doc["status"].as<const char*>());
    }

    // Hysteresis strict inequalities at 10.0f and 15.0f
    {
        FakeDistanceSensor distance;
        distance.distanceCm = 20.0f; // EMPTY
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0);
        distance.distanceCm = 10.0f; // == occupiedCm: stays EMPTY
        slotTelemetry.loop(500);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        distance.distanceCm = 9.999f; // < occupiedCm: OCCUPIED
        slotTelemetry.loop(1000);
        TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

        distance.distanceCm = 15.0f; // == emptyCm: stays OCCUPIED
        slotTelemetry.loop(1500);
        TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

        distance.distanceCm = 15.001f; // > emptyCm: EMPTY
        slotTelemetry.loop(2000);
        TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());
    }
}

void test_reset_from_occupied_and_after_failed_publish_preserves_hysteresis() {
    // 1. reset() when _hysteresisStatus is OCCUPIED and sensor reads mid-band 13.0f
    {
        FakeDistanceSensor distance;
        distance.distanceCm = 5.0f; // OCCUPIED
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(1000);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        slotTelemetry.reset();
        distance.distanceCm = 13.0f; // mid-band above midpoint 12.5
        slotTelemetry.loop(1001);
        TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
        TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
        TEST_ASSERT_EQUAL_UINT32(1001u, doc["uptime_ms"].as<uint32_t>());
    }

    // 2. reset() after a failed publish forces immediate publish and preserves _hysteresisStatus
    {
        FakeDistanceSensor distance;
        distance.distanceCm = 30.0f; // EMPTY
        FakeMqttClient mqtt;
        SlotTelemetry slotTelemetry(makeDefaultConfig(), distance, mqtt);

        slotTelemetry.loop(0);
        distance.distanceCm = 5.0f; // OCCUPIED while publish fails
        mqtt.failNextPublish = true;
        slotTelemetry.loop(500);
        TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

        slotTelemetry.reset();
        distance.distanceCm = 13.0f; // mid-band above midpoint 12.5
        slotTelemetry.loop(501);
        TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[2].payload));
        TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
        TEST_ASSERT_EQUAL_UINT32(501u, doc["uptime_ms"].as<uint32_t>());
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_initial_loop_reads_and_publishes_slot_state);
    RUN_TEST(test_respects_read_interval_between_loops);
    RUN_TEST(test_publishes_early_on_status_change_and_respects_hysteresis);
    RUN_TEST(test_publishes_unknown_with_null_distance_when_sensor_fails);
    RUN_TEST(test_periodic_publish_when_unchanged_and_shifted_baseline_after_early_publish);
    RUN_TEST(test_failed_mqtt_publish_preserves_status_and_retries_on_next_read);
    RUN_TEST(test_reset_forces_immediate_read_and_publish_while_preserving_hysteresis);
    RUN_TEST(test_millis_rollover);
    RUN_TEST(test_null_or_empty_topic_skips_read_and_publish_safely);
    RUN_TEST(test_publish_interval_rollover_when_status_unchanged);
    RUN_TEST(test_hysteresis_return_path_occupied_to_empty);
    RUN_TEST(test_recovery_from_unknown_to_empty_and_occupied);
    RUN_TEST(test_failed_publish_then_hysteresis_drift_retries_new_status);
    RUN_TEST(test_invalid_float_readings_publish_unknown_with_null_distance);
    RUN_TEST(test_exact_float_and_threshold_boundaries);
    RUN_TEST(test_reset_from_occupied_and_after_failed_publish_preserves_hysteresis);
    return UNITY_END();
}
