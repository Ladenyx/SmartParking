#include <unity.h>
#include <light_logic.h>

using namespace LightLogic;

void setUp() {}
void tearDown() {}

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

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_light_adc_reverse_mapping_and_clamping);
    RUN_TEST(test_light_change_threshold);
    return UNITY_END();
}