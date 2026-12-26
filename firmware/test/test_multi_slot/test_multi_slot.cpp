#include <unity.h>
#include <ArduinoJson.h>
#include <slot_telemetry.h>
#include <light_telemetry.h>
#include "../support/fakes.h"
#include <string>
#include <vector>

namespace {
using TestFakes::FakeDistanceSensor;
using TestFakes::FakeLightSensor;
using TestFakes::FakeMqttClient;
using TestFakes::PublishedMessage;

constexpr char SLOT1_TOPIC[] = "smartparking/slot1/state";
constexpr char SLOT2_TOPIC[] = "smartparking/slot2/state";
constexpr char SLOT3_TOPIC[] = "smartparking/slot3/state";
constexpr char LIGHT_TOPIC[] = "smartparking/light/state";

SlotTelemetry::Config makeSlotConfig(
    const char* topic,
    uint32_t readIntervalMs,
    uint32_t publishIntervalMs,
    SlotLogic::OccupancyThresholds thresholds
) {
    return SlotTelemetry::Config{
        .stateTopic = topic,
        .readIntervalMs = readIntervalMs,
        .publishIntervalMs = publishIntervalMs,
        .thresholds = thresholds
    };
}

LightTelemetry::Config makeLightConfig(uint32_t readIntervalMs, uint32_t publishIntervalMs) {
    return LightTelemetry::Config{
        .stateTopic = LIGHT_TOPIC,
        .readIntervalMs = readIntervalMs,
        .publishIntervalMs = publishIntervalMs,
        .ldrAdcDark = 2000,
        .ldrAdcBright = 0,
        .changeThresholdPct = 3
    };
}
} // namespace

void setUp() {}
void tearDown() {}

void test_topic_isolation_between_slot1_and_slot2() {
    FakeDistanceSensor sensor1;
    sensor1.distanceCm = 30.0f; // EMPTY
    FakeDistanceSensor sensor2;
    sensor2.distanceCm = 30.0f; // EMPTY
    FakeLightSensor lightSensor;
    lightSensor.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;

    SlotTelemetry slot1(
        makeSlotConfig(SLOT1_TOPIC, 500, 5000, {10.0f, 15.0f}),
        sensor1,
        mqtt
    );
    SlotTelemetry slot2(
        makeSlotConfig(SLOT2_TOPIC, 500, 5000, {10.0f, 15.0f}),
        sensor2,
        mqtt
    );
    LightTelemetry light(makeLightConfig(500, 5000), lightSensor, mqtt);

    slot1.loop(0);
    slot2.loop(0);
    light.loop(0);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    // Only slot1 becomes OCCUPIED; slot2 and light remain unchanged
    sensor1.distanceCm = 6.0f;
    slot1.loop(500);
    slot2.loop(500);
    light.loop(500);

    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    const PublishedMessage* slot1Msg = mqtt.lastForTopic(SLOT1_TOPIC);
    const PublishedMessage* slot2Msg = mqtt.lastForTopic(SLOT2_TOPIC);
    TEST_ASSERT_NOT_NULL(slot1Msg);
    TEST_ASSERT_NOT_NULL(slot2Msg);

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, slot1Msg->payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(500u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_FALSE(deserializeJson(doc, slot2Msg->payload));
    TEST_ASSERT_EQUAL_STRING("EMPTY", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(0u, doc["uptime_ms"].as<uint32_t>());
}

void test_fault_isolation_when_slot1_sensor_fails() {
    FakeDistanceSensor sensor1;
    sensor1.distanceCm = 30.0f; // EMPTY
    FakeDistanceSensor sensor2;
    sensor2.distanceCm = 30.0f; // EMPTY
    FakeLightSensor lightSensor;
    lightSensor.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;

    SlotTelemetry slot1(
        makeSlotConfig(SLOT1_TOPIC, 500, 5000, {10.0f, 15.0f}),
        sensor1,
        mqtt
    );
    SlotTelemetry slot2(
        makeSlotConfig(SLOT2_TOPIC, 500, 5000, {10.0f, 15.0f}),
        sensor2,
        mqtt
    );
    LightTelemetry light(makeLightConfig(500, 5000), lightSensor, mqtt);

    slot1.loop(0);
    slot2.loop(0);
    light.loop(0);

    // slot1 fails -> UNKNOWN with null distance; slot2 transitions to OCCUPIED; light updates to 80%
    sensor1.valid = false;
    sensor2.distanceCm = 7.0f;
    lightSensor.rawAdc = 400; // 80%

    slot1.loop(500);
    slot2.loop(500);
    light.loop(500);

    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(LIGHT_TOPIC));

    JsonDocument doc;
    const PublishedMessage* slot1Msg = mqtt.lastForTopic(SLOT1_TOPIC);
    TEST_ASSERT_NOT_NULL(slot1Msg);
    TEST_ASSERT_FALSE(deserializeJson(doc, slot1Msg->payload));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", doc["status"].as<const char*>());
    TEST_ASSERT_TRUE(doc["distance_cm"].isNull());

    doc.clear();
    const PublishedMessage* slot2Msg = mqtt.lastForTopic(SLOT2_TOPIC);
    TEST_ASSERT_NOT_NULL(slot2Msg);
    TEST_ASSERT_FALSE(deserializeJson(doc, slot2Msg->payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 7.0f, doc["distance_cm"].as<float>());

    doc.clear();
    const PublishedMessage* lightMsg = mqtt.lastForTopic(LIGHT_TOPIC);
    TEST_ASSERT_NOT_NULL(lightMsg);
    TEST_ASSERT_FALSE(deserializeJson(doc, lightMsg->payload));
    TEST_ASSERT_EQUAL_UINT8(80, doc["light_pct"].as<uint8_t>());
}

void test_independent_thresholds_and_schedules_across_slots_and_light() {
    FakeDistanceSensor sensor1;
    sensor1.distanceCm = 18.0f; // EMPTY for {10, 15}
    FakeDistanceSensor sensor2;
    sensor2.distanceCm = 18.0f; // OCCUPIED for {20, 30}
    FakeLightSensor lightSensor;
    lightSensor.rawAdc = 1000; // 50%
    FakeMqttClient mqtt;

    SlotTelemetry slot1(
        makeSlotConfig(SLOT1_TOPIC, 500, 5000, {10.0f, 15.0f}),
        sensor1,
        mqtt
    );
    SlotTelemetry slot2(
        makeSlotConfig(SLOT2_TOPIC, 1000, 3000, {20.0f, 30.0f}),
        sensor2,
        mqtt
    );
    LightTelemetry light(makeLightConfig(2000, 6000), lightSensor, mqtt);

    auto tickAll = [&](uint32_t nowMs) {
        slot1.loop(nowMs);
        slot2.loop(nowMs);
        light.loop(nowMs);
    };

    // t = 0: initial reads & publishes for all 3; same 18 cm classified differently
    tickAll(0);
    TEST_ASSERT_EQUAL_INT(1, sensor1.readCount);
    TEST_ASSERT_EQUAL_INT(1, sensor2.readCount);
    TEST_ASSERT_EQUAL_INT(1, lightSensor.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.lastForTopic(SLOT1_TOPIC)->payload));
    TEST_ASSERT_EQUAL_STRING("EMPTY", doc["status"].as<const char*>());

    doc.clear();
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.lastForTopic(SLOT2_TOPIC)->payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());

    // t = 500: only slot1 reads
    tickAll(500);
    TEST_ASSERT_EQUAL_INT(2, sensor1.readCount);
    TEST_ASSERT_EQUAL_INT(1, sensor2.readCount);
    TEST_ASSERT_EQUAL_INT(1, lightSensor.readCount);

    // t = 1000: slot1 & slot2 read; light still waiting for 2000 ms
    tickAll(1000);
    TEST_ASSERT_EQUAL_INT(3, sensor1.readCount);
    TEST_ASSERT_EQUAL_INT(2, sensor2.readCount);
    TEST_ASSERT_EQUAL_INT(1, lightSensor.readCount);

    // t = 2000: all three read (light first subsequent read)
    tickAll(2000);
    TEST_ASSERT_EQUAL_INT(4, sensor1.readCount);
    TEST_ASSERT_EQUAL_INT(3, sensor2.readCount);
    TEST_ASSERT_EQUAL_INT(2, lightSensor.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    // t = 3000: only slot2 hits its 3000 ms periodic publish
    tickAll(3000);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    // t = 4000: all three read on schedule, none due to publish yet
    tickAll(4000);
    TEST_ASSERT_EQUAL_INT(3, lightSensor.readCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    // t = 5000: only slot1 hits its 5000 ms periodic publish
    tickAll(5000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    // t = 6000: slot2 hits second 3000 ms periodic publish and light hits its 6000 ms periodic publish
    tickAll(6000);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(LIGHT_TOPIC));
}

void test_three_slots_asymmetric_schedules_and_rollover_isolation() {
    FakeDistanceSensor sensor1;
    sensor1.distanceCm = 30.0f; // EMPTY
    FakeDistanceSensor sensor2;
    sensor2.distanceCm = 18.0f; // OCCUPIED for {20, 30}
    FakeDistanceSensor sensor3;
    sensor3.distanceCm = 5.0f;  // OCCUPIED for {10, 15}
    FakeLightSensor lightSensor;
    lightSensor.rawAdc = 1000;  // 50%
    FakeMqttClient mqtt;

    SlotTelemetry slot1(makeSlotConfig(SLOT1_TOPIC, 500, 5000, {10.0f, 15.0f}), sensor1, mqtt);
    SlotTelemetry slot2(makeSlotConfig(SLOT2_TOPIC, 1000, 3000, {20.0f, 30.0f}), sensor2, mqtt);
    SlotTelemetry slot3(makeSlotConfig(SLOT3_TOPIC, 750, 4000, {10.0f, 15.0f}), sensor3, mqtt);
    LightTelemetry light(makeLightConfig(1500, 6000), lightSensor, mqtt);

    auto tickAll = [&](uint32_t nowMs) {
        slot1.loop(nowMs);
        slot2.loop(nowMs);
        slot3.loop(nowMs);
        light.loop(nowMs);
    };

    const uint32_t t0 = 0xFFFFFA00u;
    tickAll(t0);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT3_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    // Across uint32_t rollover (+3000 ms): only slot2 hits its 3000 ms periodic publish
    tickAll(t0 + 3000u);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(SLOT3_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    // +4000 ms: slot3 hits its 4000 ms periodic publish; slot1 fails sensor -> UNKNOWN
    sensor1.valid = false;
    tickAll(t0 + 4000u);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT1_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT2_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.countForTopic(SLOT3_TOPIC));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.countForTopic(LIGHT_TOPIC));

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.lastForTopic(SLOT1_TOPIC)->payload));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", doc["status"].as<const char*>());

    doc.clear();
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.lastForTopic(SLOT3_TOPIC)->payload));
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(t0 + 4000u, doc["uptime_ms"].as<uint32_t>());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_topic_isolation_between_slot1_and_slot2);
    RUN_TEST(test_fault_isolation_when_slot1_sensor_fails);
    RUN_TEST(test_independent_thresholds_and_schedules_across_slots_and_light);
    RUN_TEST(test_three_slots_asymmetric_schedules_and_rollover_isolation);
    return UNITY_END();
}
