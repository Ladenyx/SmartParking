#include <unity.h>
#include <parking_logic.h>

using namespace ParkingLogic;

void setUp() {};
void tearDown() {}

void test_slot_invalid_returns_unknown() {
    TEST_ASSERT_TRUE(classifySlotStatus(false, 15, SlotStatus::EMPTY) == SlotStatus::UNKNOWN);
}

void test_slot_occupied_and_tempy_thresholds() {
    TEST_ASSERT_TRUE(classifySlotStatus(true, 14.9f, SlotStatus::EMPTY) == SlotStatus::OCCUPIED);
    TEST_ASSERT_TRUE(classifySlotStatus(true, 20.1f, SlotStatus::EMPTY) == SlotStatus::EMPTY);
}

void test_slot_hysteresis_keeps_previous_state() {
    TEST_ASSERT_TRUE(classifySlotStatus(true, 17.0f, SlotStatus::EMPTY) == SlotStatus::EMPTY);
    TEST_ASSERT_TRUE(classifySlotStatus(true, 18.0f, SlotStatus::OCCUPIED) == SlotStatus::OCCUPIED);
}

void test_slot_hysteresis_from_unknown_uses_midpoint() {
    TEST_ASSERT_TRUE(classifySlotStatus(true, 16.0f, SlotStatus::UNKNOWN) == SlotStatus::OCCUPIED);
    TEST_ASSERT_TRUE(classifySlotStatus(true, 18.0f, SlotStatus::UNKNOWN) == SlotStatus::EMPTY);
}

void test_round_distance_one_decimal() {
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.2f, roundDistanceOneDecimal(45.24f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.3f, roundDistanceOneDecimal(45.26f));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_slot_invalid_returns_unknown);
    RUN_TEST(test_slot_occupied_and_tempy_thresholds);
    RUN_TEST(test_slot_hysteresis_keeps_previous_state);
    RUN_TEST(test_slot_hysteresis_from_unknown_uses_midpoint);
    RUN_TEST(test_round_distance_one_decimal);
    return UNITY_END();
}