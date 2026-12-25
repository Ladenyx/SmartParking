#include <unity.h>
#include <debouncer.h>

void setUp() {}
void tearDown() {}

constexpr uint8_t TEST_CONFIRM_SAMPLES = 3;
enum class TestState: uint8_t {
    STATE_A,
    STATE_B,
    STATE_C
};

void test_debouncer_initial_state() {
    Debouncer<TestState> debouncer(TEST_CONFIRM_SAMPLES, TestState::STATE_B);
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_B);
}

void test_debouncer_waits_for_confirm_samples() {
    Debouncer<TestState> debouncer(TEST_CONFIRM_SAMPLES, TestState::STATE_A);
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_A);
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_A);
    TEST_ASSERT_TRUE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_B);
}

void test_debouncer_ignores_repeated_current_state_samples() {
    Debouncer<TestState> debouncer(TEST_CONFIRM_SAMPLES, TestState::STATE_A);

    for (uint8_t sample = 0; sample < TEST_CONFIRM_SAMPLES + 2; ++sample) {
        TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_A));
        TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_A);
    }
}

void test_debouncer_resets_confirmation_when_sample_matches_current_state() {
    Debouncer<TestState> debouncer(TEST_CONFIRM_SAMPLES, TestState::STATE_A);
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_A));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_A);
    TEST_ASSERT_TRUE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_B);
}

void test_debouncer_restarts_confirmation_for_new_candidate() {
    Debouncer<TestState> debouncer(TEST_CONFIRM_SAMPLES, TestState::STATE_A);
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_C));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_A);
    TEST_ASSERT_TRUE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_B);
}

void test_debouncer_supports_multiple_state_changes() {
    Debouncer<TestState> debouncer(TEST_CONFIRM_SAMPLES, TestState::STATE_A);
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.update(TestState::STATE_B));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_B);

    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_C));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_C));
    TEST_ASSERT_TRUE(debouncer.update(TestState::STATE_C));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_C);

    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_A));
    TEST_ASSERT_FALSE(debouncer.update(TestState::STATE_A));
    TEST_ASSERT_TRUE(debouncer.update(TestState::STATE_A));
    TEST_ASSERT_TRUE(debouncer.state() == TestState::STATE_A);
}

void test_debouncer_handles_minimum_confirmation_samples() {
    Debouncer<bool> oneSample(1, false);
    TEST_ASSERT_TRUE(oneSample.update(true));
    TEST_ASSERT_TRUE(oneSample.state());

    Debouncer<bool> zeroSamples(0, false);
    TEST_ASSERT_TRUE(zeroSamples.update(true));
    TEST_ASSERT_TRUE(zeroSamples.state());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_debouncer_initial_state);
    RUN_TEST(test_debouncer_waits_for_confirm_samples);
    RUN_TEST(test_debouncer_ignores_repeated_current_state_samples);
    RUN_TEST(test_debouncer_resets_confirmation_when_sample_matches_current_state);
    RUN_TEST(test_debouncer_restarts_confirmation_for_new_candidate);
    RUN_TEST(test_debouncer_supports_multiple_state_changes);
    RUN_TEST(test_debouncer_handles_minimum_confirmation_samples);
    return UNITY_END();
}
