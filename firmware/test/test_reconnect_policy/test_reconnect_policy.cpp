#include <unity.h>
#include <reconnect_policy.h>

namespace {
constexpr uint8_t toUint8(ReconnectPolicy::Action action) {
    return static_cast<uint8_t>(action);
}
} // namespace

#define ASSERT_ACTION_EQ(expected, actual) \
    TEST_ASSERT_EQUAL_UINT8(toUint8(expected), toUint8(actual))

void setUp() {}
void tearDown() {}

void test_reconnect_policy_reconnect_and_start_fallback() {
    ReconnectPolicy::Config config{10000, 3};
    ReconnectPolicy policy(config);

    // Simulate reconnect attempts
    auto action1 = policy.evaluate(false, 0); // 1st reconnect attempt
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action1);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());

    auto action2 = policy.evaluate(false, 5000); // Not enough time passed
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action2);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());

    auto action3 = policy.evaluate(false, 10000); // 2nd reconnect attempt
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action3);
    TEST_ASSERT_EQUAL_UINT8(2, policy.reconnectAttempts());

    auto action4 = policy.evaluate(false, 20000); // 3rd reconnect attempt
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action4);
    TEST_ASSERT_EQUAL_UINT8(3, policy.reconnectAttempts());

    auto action5 = policy.evaluate(false, 30000); // Exceeded max attempts
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::START_FALLBACK, action5);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());
}

void test_reconnect_policy_retry_interval_boundary() {
    ReconnectPolicy::Config config{10000, 3};
    ReconnectPolicy policy(config);

    auto action1 = policy.evaluate(false, 0);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action1);

    auto action2 = policy.evaluate(false, 9999);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action2);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());

    auto action3 = policy.evaluate(false, 10000);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action3);
    TEST_ASSERT_EQUAL_UINT8(2, policy.reconnectAttempts());
}

void test_reconnect_policy_reset_behavior() {
    ReconnectPolicy::Config config{10000, 3};
    ReconnectPolicy policy(config);

    // Simulate reconnect attempts
    policy.evaluate(false, 0); // 1st reconnect attempt
    policy.evaluate(false, 10000); // 2nd reconnect attempt

    // Reset the policy
    policy.resetWithCooldown(200000);

    // Now simulate a disconnect after reset
    auto action1 = policy.evaluate(false, 205000); // Not enough time passed
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action1);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());

    auto action2 = policy.evaluate(false, 210000); // Enough time passed
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action2);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());
}

void test_reconnect_policy_reset_clears_retry_baseline() {
    ReconnectPolicy::Config config{1000, 3};
    ReconnectPolicy policy(config);

    policy.evaluate(false, 0);
    policy.evaluate(false, 1000);
    policy.reset();

    auto action = policy.evaluate(false, 1001);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());
}

void test_reconnect_policy_reset_with_cooldown_at_zero() {
    ReconnectPolicy::Config config{1000, 3};
    ReconnectPolicy policy(config);

    policy.resetWithCooldown(0);

    auto action = policy.evaluate(false, 0);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());
}

void test_reconnect_policy_millis_rollover() {
    ReconnectPolicy::Config config{20, 3};
    ReconnectPolicy policy(config);

    policy.resetWithCooldown(0xFFFFFFF0u); // Reset at a high value

    // Simulate a reconnect attempt after rollover
    auto action1 = policy.evaluate(false, 0x00000010u); // 32 ms later
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action1);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());

    // Now test with a larger retryIntervalMs
    ReconnectPolicy::Config config2{100, 3};
    ReconnectPolicy policy2(config2);
    policy2.resetWithCooldown(0xFFFFFFF0u);

    auto action2 = policy2.evaluate(false, 0x00000010u); // 32 ms later
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action2);
    TEST_ASSERT_EQUAL_UINT8(0, policy2.reconnectAttempts());

    // Rollover directly between two RECONNECT evaluations
    ReconnectPolicy::Config config3{20, 3};
    ReconnectPolicy policy3(config3);
    auto action3 = policy3.evaluate(false, 0xFFFFFFF0u);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action3);
    TEST_ASSERT_EQUAL_UINT8(1, policy3.reconnectAttempts());

    auto action4 = policy3.evaluate(false, 0x00000003u); // 19 ms later
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action4);
    TEST_ASSERT_EQUAL_UINT8(1, policy3.reconnectAttempts());

    auto action5 = policy3.evaluate(false, 0x00000010u); // 32 ms later
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action5);
    TEST_ASSERT_EQUAL_UINT8(2, policy3.reconnectAttempts());
}

void test_reconnect_policy_max_attempts_zero() {
    ReconnectPolicy::Config config{1000, 0};
    ReconnectPolicy policy(config);

    auto action = policy.evaluate(false, 0);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::START_FALLBACK, action);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());

    const uint32_t tDoneMs = 100;
    policy.resetWithCooldown(tDoneMs);

    auto actionBeforeCooldown = policy.evaluate(false, tDoneMs + 999);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, actionBeforeCooldown);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());

    auto actionAfterCooldown = policy.evaluate(false, tDoneMs + 1000);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::START_FALLBACK, actionAfterCooldown);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());
}

void test_reconnect_policy_connected_resets_attempts_and_retry_baseline() {
    ReconnectPolicy::Config config{1000, 3};
    ReconnectPolicy policy(config);

    // Simulate reconnect attempts
    policy.evaluate(false, 0); // 1st reconnect attempt
    policy.evaluate(false, 1000); // 2nd reconnect attempt

    // Now simulate a successful connection
    auto action = policy.evaluate(true, 2000);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());

    // Now simulate a disconnect after successful connection
    auto action2 = policy.evaluate(false, 2100); // Should trigger RECONNECT immediately
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action2);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());
}

void test_reconnect_policy_zero_retry_interval() {
    ReconnectPolicy::Config config{0, 2};
    ReconnectPolicy policy(config);

    auto action1 = policy.evaluate(false, 100);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action1);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());

    auto action2 = policy.evaluate(false, 100);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action2);
    TEST_ASSERT_EQUAL_UINT8(2, policy.reconnectAttempts());

    auto action3 = policy.evaluate(false, 100);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::START_FALLBACK, action3);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());

    policy.resetWithCooldown(100);
    auto actionAfterCooldown = policy.evaluate(false, 100);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, actionAfterCooldown);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());
}

void test_reconnect_policy_fallback_self_cooldown_without_reset() {
    ReconnectPolicy::Config config{1000, 1};
    ReconnectPolicy policy(config);

    auto action1 = policy.evaluate(false, 0);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action1);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());

    auto action2 = policy.evaluate(false, 1000);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::START_FALLBACK, action2);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());

    // Without calling resetWithCooldown(), cooldown still runs from START_FALLBACK time (1000)
    auto action3 = policy.evaluate(false, 1999);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::NONE, action3);
    TEST_ASSERT_EQUAL_UINT8(0, policy.reconnectAttempts());

    auto action4 = policy.evaluate(false, 2000);
    ASSERT_ACTION_EQ(ReconnectPolicy::Action::RECONNECT, action4);
    TEST_ASSERT_EQUAL_UINT8(1, policy.reconnectAttempts());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_reconnect_policy_reconnect_and_start_fallback);
    RUN_TEST(test_reconnect_policy_retry_interval_boundary);
    RUN_TEST(test_reconnect_policy_reset_behavior);
    RUN_TEST(test_reconnect_policy_reset_clears_retry_baseline);
    RUN_TEST(test_reconnect_policy_reset_with_cooldown_at_zero);
    RUN_TEST(test_reconnect_policy_millis_rollover);
    RUN_TEST(test_reconnect_policy_max_attempts_zero);
    RUN_TEST(test_reconnect_policy_connected_resets_attempts_and_retry_baseline);
    RUN_TEST(test_reconnect_policy_zero_retry_interval);
    RUN_TEST(test_reconnect_policy_fallback_self_cooldown_without_reset);
    return UNITY_END();
}