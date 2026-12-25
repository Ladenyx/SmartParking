#include <unity.h>
#include <gate_type.h>
#include <cstring>

using namespace GateType;

void setUp() {}
void tearDown() {}

void test_parse_gate_action() {
    GateAction action;
    TEST_ASSERT_TRUE(parseGateAction("OPEN", action));
    TEST_ASSERT_TRUE(action == GateAction::OPEN);

    TEST_ASSERT_TRUE(parseGateAction("CLOSE", action));
    TEST_ASSERT_TRUE(action == GateAction::CLOSE);

    TEST_ASSERT_FALSE(parseGateAction("INVALID", action));
    TEST_ASSERT_FALSE(parseGateAction(nullptr, action));
    TEST_ASSERT_FALSE(parseGateAction("CLOSED", action));
    TEST_ASSERT_FALSE(parseGateAction("open", action));
}


void test_gate_state_to_string() {
    TEST_ASSERT_TRUE(std::strcmp(gateStateToString(GateState::OPEN), "OPEN") == 0);
    TEST_ASSERT_TRUE(std::strcmp(gateStateToString(GateState::CLOSED), "CLOSED") == 0);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_gate_action);
    RUN_TEST(test_gate_state_to_string);
    return UNITY_END();
}
