#include <unity.h>
#include <slot_logic.h>
#include <stdint.h>

using namespace SlotLogic;

void setUp() {}
void tearDown() {}

constexpr uint8_t OCCUPIED_THRESHOLD_CM = 10;
constexpr uint8_t EMPTY_THRESHOLD_CM = 15;
constexpr OccupancyThresholds TEST_THRESHOLDS {OCCUPIED_THRESHOLD_CM, EMPTY_THRESHOLD_CM};
constexpr float MIDPOINT_THRESHOLD_CM = (OCCUPIED_THRESHOLD_CM + EMPTY_THRESHOLD_CM) * 0.5f;

void test_slot_invalid_returns_unknown() {
    TEST_ASSERT_TRUE(classifySlotStatus(false, OCCUPIED_THRESHOLD_CM, SlotStatus::EMPTY, TEST_THRESHOLDS) == SlotStatus::UNKNOWN);
}

void test_slot_occupied_and_empty_thresholds() {
    TEST_ASSERT_TRUE(classifySlotStatus(true, OCCUPIED_THRESHOLD_CM - 0.1f, SlotStatus::EMPTY, TEST_THRESHOLDS) == SlotStatus::OCCUPIED);
    TEST_ASSERT_TRUE(classifySlotStatus(true, EMPTY_THRESHOLD_CM + 0.1f, SlotStatus::OCCUPIED, TEST_THRESHOLDS) == SlotStatus::EMPTY);
}

void test_slot_hysteresis_keeps_previous_state() {
    TEST_ASSERT_TRUE(classifySlotStatus(true, MIDPOINT_THRESHOLD_CM, SlotStatus::EMPTY, TEST_THRESHOLDS) == SlotStatus::EMPTY);
    TEST_ASSERT_TRUE(classifySlotStatus(true, MIDPOINT_THRESHOLD_CM, SlotStatus::OCCUPIED, TEST_THRESHOLDS) == SlotStatus::OCCUPIED);
}

void test_slot_hysteresis_from_unknown() {
    TEST_ASSERT_TRUE(classifySlotStatus(true, MIDPOINT_THRESHOLD_CM - 0.1f, SlotStatus::UNKNOWN, TEST_THRESHOLDS) == SlotStatus::OCCUPIED);
    TEST_ASSERT_TRUE(classifySlotStatus(true, MIDPOINT_THRESHOLD_CM + 0.1f, SlotStatus::UNKNOWN, TEST_THRESHOLDS) == SlotStatus::EMPTY);
}

void test_round_distance_one_decimal() {
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.2f, roundDistanceOneDecimal(45.24f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.3f, roundDistanceOneDecimal(45.26f));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_slot_invalid_returns_unknown);
    RUN_TEST(test_slot_occupied_and_empty_thresholds);
    RUN_TEST(test_slot_hysteresis_keeps_previous_state);
    RUN_TEST(test_slot_hysteresis_from_unknown);
    RUN_TEST(test_round_distance_one_decimal);
    return UNITY_END();
}