#include <unity.h>
#include <led_type.h>
#include <cstring>

using namespace LedType;

void setUp() {}
void tearDown() {}

void test_parse_led_color() {
    LedColor color;
    TEST_ASSERT_TRUE(parseLedColor("OFF", color));
    TEST_ASSERT_TRUE(color == LedColor::OFF);

    TEST_ASSERT_TRUE(parseLedColor("RED", color));
    TEST_ASSERT_TRUE(color == LedColor::RED);

    TEST_ASSERT_TRUE(parseLedColor("GREEN", color));
    TEST_ASSERT_TRUE(color == LedColor::GREEN);

    TEST_ASSERT_FALSE(parseLedColor("INVALID", color));
}

void test_led_color_to_string() {
    TEST_ASSERT_TRUE(std::strcmp(ledColorToString(LedColor::OFF), "OFF") == 0);
    TEST_ASSERT_TRUE(std::strcmp(ledColorToString(LedColor::RED), "RED") == 0);
    TEST_ASSERT_TRUE(std::strcmp(ledColorToString(LedColor::GREEN), "GREEN") == 0);
}

void test_parse_led_color_null() {
    LedColor color;
    TEST_ASSERT_FALSE(parseLedColor(nullptr, color));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_led_color);
    RUN_TEST(test_led_color_to_string);
    RUN_TEST(test_parse_led_color_null);
    return UNITY_END();
}