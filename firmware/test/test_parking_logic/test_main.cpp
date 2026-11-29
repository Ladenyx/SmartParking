#include <unity.h>
#include <parking_logic.h>

using namespace ParkingLogic;

void setUp() {}
void tearDown() {}

void test_slot_invalid_returns_unknown() {
    TEST_ASSERT_TRUE(classifySlotStatus(false, 15, SlotStatus::EMPTY) == SlotStatus::UNKNOWN);
}

void test_slot_occupied_and_empty_thresholds() {
    TEST_ASSERT_TRUE(classifySlotStatus(true, 14.9f, SlotStatus::EMPTY) == SlotStatus::OCCUPIED);
    TEST_ASSERT_TRUE(classifySlotStatus(true, 20.1f, SlotStatus::OCCUPIED) == SlotStatus::EMPTY);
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

void test_light_adc_reverse_mapping_and_clamping() {
    TEST_ASSERT_EQUAL_UINT8(0, adcToLightPercent(2388, 2388, 0));
    TEST_ASSERT_EQUAL_UINT8(100, adcToLightPercent(0, 2388, 0));
    TEST_ASSERT_EQUAL_UINT8(50, adcToLightPercent(1194, 2388, 0));
    TEST_ASSERT_EQUAL_UINT8(0, adcToLightPercent(3000, 2388, 0));
    TEST_ASSERT_EQUAL_UINT8(100, adcToLightPercent(-10, 2388, 0));
    TEST_ASSERT_EQUAL_UINT8(0, adcToLightPercent(0, 1000, 1000)); // adcDark = adcBright
}

void test_light_change_threshold() {
    TEST_ASSERT_TRUE(shouldPublishLightChange(100, -1, 3) == true);
    TEST_ASSERT_TRUE(shouldPublishLightChange(52, 50, 3) == false);
    TEST_ASSERT_TRUE(shouldPublishLightChange(47, 50, 3) == true);
    TEST_ASSERT_TRUE(shouldPublishLightChange(53, 50, 3) == true);
}

void test_gate_action_and_led_color_validation() {
    TEST_ASSERT_TRUE(isValidGateAction("OPEN") == true);
    TEST_ASSERT_TRUE(isValidGateAction("CLOSE") == true);
    TEST_ASSERT_TRUE(isValidGateAction("CLOSED") == false);
    TEST_ASSERT_TRUE(isValidGateAction("open") == false);
    TEST_ASSERT_TRUE(isValidGateAction("close") == false);
    TEST_ASSERT_TRUE(isValidGateAction("random") == false);
    TEST_ASSERT_TRUE(isValidGateAction(nullptr) == false);

    TEST_ASSERT_TRUE(isValidLedColor("OFF") == true);
    TEST_ASSERT_TRUE(isValidLedColor("GREEN") == true);
    TEST_ASSERT_TRUE(isValidLedColor("RED") == true);
    TEST_ASSERT_TRUE(isValidLedColor("BLUE") == false);
    TEST_ASSERT_TRUE(isValidLedColor("off") == false);
    TEST_ASSERT_TRUE(isValidLedColor("green") == false);
    TEST_ASSERT_TRUE(isValidLedColor("red") == false);
    TEST_ASSERT_TRUE(isValidLedColor(nullptr) == false);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_slot_invalid_returns_unknown);
    RUN_TEST(test_slot_occupied_and_empty_thresholds);
    RUN_TEST(test_slot_hysteresis_keeps_previous_state);
    RUN_TEST(test_slot_hysteresis_from_unknown_uses_midpoint);
    RUN_TEST(test_round_distance_one_decimal);
    RUN_TEST(test_light_adc_reverse_mapping_and_clamping);
    RUN_TEST(test_light_change_threshold);
    RUN_TEST(test_gate_action_and_led_color_validation);
    return UNITY_END();
}