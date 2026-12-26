#include <unity.h>
#include <ArduinoJson.h>
#include <command_dispatcher.h>
#include <cstring>
#include <string>
#include <vector>

namespace {
constexpr char GATE_CMD[] = "smartparking/gate/cmd";
constexpr char GATE_STATE[] = "smartparking/gate/state";
constexpr char LED_CMD[] = "smartparking/led/cmd";
constexpr char LED_STATE[] = "smartparking/led/state";
constexpr char DEVICE_STATUS[] = "smartparking/device/status";

struct PublishedMessage {
    std::string topic;
    std::string payload;
};

class FakeGate : public IGate {
public:
    GateType::GateState state = GateType::GateState::CLOSED;
    bool failApply = false;
    int applyCount = 0;

    bool apply(GateType::GateAction action, const char*& outError) override {
        ++applyCount;
        outError = nullptr;
        if (failApply) {
            outError = "SERVO_NOT_READY";
            return false;
        }
        state = (action == GateType::GateAction::OPEN)
            ? GateType::GateState::OPEN
            : GateType::GateState::CLOSED;
        return true;
    }

    GateType::GateState currentState() const override {
        return state;
    }
};

class FakeLed : public ILed {
public:
    LedType::LedColor color = LedType::LedColor::OFF;
    int setCount = 0;

    void setColor(LedType::LedColor newColor) override {
        ++setCount;
        color = newColor;
    }

    LedType::LedColor currentColor() const override {
        return color;
    }
};

class FakeMqttClient : public IMqttClient {
public:
    bool publishResult = true;
    bool failNextPublish = false;
    int failSubscribeAt = 0; // 1-based index of the subscribe call that fails; 0 = never
    std::vector<std::string> subscribedTopics;
    std::vector<PublishedMessage> messages;

    bool publishRetained(const char* topic, const char* payload) override {
        messages.push_back(PublishedMessage{topic, payload});
        if (failNextPublish) {
            failNextPublish = false;
            return false;
        }
        return publishResult;
    }

    bool subscribeCmd(const char* topic) override {
        subscribedTopics.push_back(topic);
        return failSubscribeAt == 0
            || static_cast<int>(subscribedTopics.size()) != failSubscribeAt;
    }
};

CommandDispatcher::Config makeConfig() {
    return CommandDispatcher::Config{
        .gateCmdTopic = GATE_CMD,
        .gateStateTopic = GATE_STATE,
        .ledCmdTopic = LED_CMD,
        .ledStateTopic = LED_STATE,
        .deviceStatusTopic = DEVICE_STATUS
    };
}

void dispatch(CommandDispatcher& dispatcher, const char* topic, const char* json, uint32_t nowMs) {
    dispatcher.handleCommand(
        topic,
        reinterpret_cast<const uint8_t*>(json),
        std::strlen(json),
        nowMs
    );
}
} // namespace

void setUp() {}
void tearDown() {}

void test_valid_gate_command_applies_action_and_publishes_ack() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);

    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-1","action":"OPEN"})", 1000);
    TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateState::OPEN), static_cast<uint8_t>(gate.state));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(GATE_STATE, mqtt.messages[0].topic.c_str());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("gate-1", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("OPEN", doc["state"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_TRUE(doc["error"].isNull());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());

    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-2","action":"CLOSE"})", 2000);
    TEST_ASSERT_EQUAL_INT(2, gate.applyCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    doc.clear();
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_STRING("gate-2", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("CLOSED", doc["state"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_UINT32(2000u, doc["uptime_ms"].as<uint32_t>());
}

void test_valid_led_command_sets_color_and_publishes_ack() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);

    const struct {
        const char* json;
        const char* cmdId;
        const char* color;
        LedType::LedColor expected;
    } cases[] = {
        {R"({"cmd_id":"led-1","color":"GREEN"})", "led-1", "GREEN", LedType::LedColor::GREEN},
        {R"({"cmd_id":"led-2","color":"RED"})", "led-2", "RED", LedType::LedColor::RED},
        {R"({"cmd_id":"led-3","color":"OFF"})", "led-3", "OFF", LedType::LedColor::OFF}
    };

    uint32_t nowMs = 100;
    size_t index = 0;
    for (const auto& tc : cases) {
        dispatch(dispatcher, LED_CMD, tc.json, nowMs);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(tc.expected), static_cast<uint8_t>(led.color));
        TEST_ASSERT_EQUAL_UINT32(index + 1, mqtt.messages.size());
        TEST_ASSERT_EQUAL_STRING(LED_STATE, mqtt.messages[index].topic.c_str());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[index].payload));
        TEST_ASSERT_EQUAL_STRING(tc.cmdId, doc["cmd_id"].as<const char*>());
        TEST_ASSERT_EQUAL_STRING(tc.color, doc["color"].as<const char*>());
        TEST_ASSERT_TRUE(doc["ok"].as<bool>());
        TEST_ASSERT_TRUE(doc["error"].isNull());
        TEST_ASSERT_EQUAL_UINT32(nowMs, doc["uptime_ms"].as<uint32_t>());

        nowMs += 100;
        ++index;
    }
    TEST_ASSERT_EQUAL_INT(3, led.setCount);
}

void test_invalid_gate_action_publishes_error_ack_without_applying() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);

    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-bad","action":"CLOSED"})", 500);

    TEST_ASSERT_EQUAL_INT(0, gate.applyCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(GATE_STATE, mqtt.messages[0].topic.c_str());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("gate-bad", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("CLOSED", doc["state"].as<const char*>());
    TEST_ASSERT_FALSE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_STRING("INVALID_ACTION", doc["error"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(500u, doc["uptime_ms"].as<uint32_t>());
}

void test_invalid_led_color_publishes_error_ack_without_setting() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);

    dispatch(dispatcher, LED_CMD, R"({"cmd_id":"led-bad","color":"BLUE"})", 600);

    TEST_ASSERT_EQUAL_INT(0, led.setCount);
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(LED_STATE, mqtt.messages[0].topic.c_str());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("led-bad", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("OFF", doc["color"].as<const char*>());
    TEST_ASSERT_FALSE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_STRING("INVALID_COLOR", doc["error"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(600u, doc["uptime_ms"].as<uint32_t>());
}

void test_gate_apply_failure_publishes_servo_not_ready_ack() {
    FakeGate gate;
    gate.failApply = true;
    FakeLed led;
    FakeMqttClient mqtt;
    CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);

    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-fail","action":"OPEN"})", 700);

    TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateState::CLOSED), static_cast<uint8_t>(gate.state));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("gate-fail", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("CLOSED", doc["state"].as<const char*>());
    TEST_ASSERT_FALSE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_STRING("SERVO_NOT_READY", doc["error"].as<const char*>());
}

void test_invalid_json_missing_cmd_id_and_wrong_topic_are_ignored() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);

    dispatch(dispatcher, GATE_CMD, "{broken", 1);
    dispatch(dispatcher, GATE_CMD, R"({"action":"OPEN"})", 2);
    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"   ","action":"OPEN"})", 3);
    dispatch(dispatcher, LED_CMD, "{broken", 4);
    dispatch(dispatcher, LED_CMD, R"({"color":"RED"})", 5);
    dispatch(dispatcher, LED_CMD, R"({"cmd_id":"","color":"RED"})", 6);
    dispatch(dispatcher, "smartparking/unknown/cmd", R"({"cmd_id":"x","action":"OPEN"})", 7);
    dispatch(dispatcher, nullptr, R"({"cmd_id":"x","action":"OPEN"})", 8);

    TEST_ASSERT_EQUAL_INT(0, gate.applyCount);
    TEST_ASSERT_EQUAL_INT(0, led.setCount);
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
}

void test_on_connected_subscribes_publishes_online_and_initial_states() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);

    TEST_ASSERT_TRUE(dispatcher.onConnected(4200));

    TEST_ASSERT_EQUAL_UINT32(2, mqtt.subscribedTopics.size());
    TEST_ASSERT_EQUAL_STRING(GATE_CMD, mqtt.subscribedTopics[0].c_str());
    TEST_ASSERT_EQUAL_STRING(LED_CMD, mqtt.subscribedTopics[1].c_str());

    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("ONLINE", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(4200u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_EQUAL_STRING(GATE_STATE, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_TRUE(doc["cmd_id"].isNull());
    TEST_ASSERT_EQUAL_STRING("CLOSED", doc["state"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_TRUE(doc["error"].isNull());
    TEST_ASSERT_EQUAL_UINT32(4200u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_EQUAL_STRING(LED_STATE, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[2].payload));
    TEST_ASSERT_TRUE(doc["cmd_id"].isNull());
    TEST_ASSERT_EQUAL_STRING("OFF", doc["color"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_TRUE(doc["error"].isNull());
    TEST_ASSERT_EQUAL_UINT32(4200u, doc["uptime_ms"].as<uint32_t>());
}

void test_on_connected_fails_when_subscribe_or_birth_publish_fails() {
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        mqtt.failSubscribeAt = 1;
        CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);
        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        mqtt.failSubscribeAt = 2;
        CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);
        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        mqtt.failNextPublish = true;
        CommandDispatcher dispatcher(makeConfig(), gate, led, mqtt);
        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
        TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_valid_gate_command_applies_action_and_publishes_ack);
    RUN_TEST(test_valid_led_command_sets_color_and_publishes_ack);
    RUN_TEST(test_invalid_gate_action_publishes_error_ack_without_applying);
    RUN_TEST(test_invalid_led_color_publishes_error_ack_without_setting);
    RUN_TEST(test_gate_apply_failure_publishes_servo_not_ready_ack);
    RUN_TEST(test_invalid_json_missing_cmd_id_and_wrong_topic_are_ignored);
    RUN_TEST(test_on_connected_subscribes_publishes_online_and_initial_states);
    RUN_TEST(test_on_connected_fails_when_subscribe_or_birth_publish_fails);
    return UNITY_END();
}
