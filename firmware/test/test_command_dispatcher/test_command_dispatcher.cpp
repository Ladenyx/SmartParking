#include <unity.h>
#include <ArduinoJson.h>
#include <command_dispatcher.h>
#include <command_handler.h>
#include <gate_controller.h>
#include <led_controller.h>
#include "../support/fakes.h"
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

static_assert(!std::is_copy_constructible<ICommandHandler>::value, "ICommandHandler must not be copy constructible");
static_assert(!std::is_copy_assignable<ICommandHandler>::value, "ICommandHandler must not be copy assignable");

namespace {
using TestFakes::FakeMqttClient;
using TestFakes::PublishedMessage;

constexpr char GATE_CMD[] = "smartparking/gate/cmd";
constexpr char GATE_STATE[] = "smartparking/gate/state";
constexpr char GATE_ENTRY_CMD[] = "smartparking/gate/entry/cmd";
constexpr char GATE_ENTRY_STATE[] = "smartparking/gate/entry/state";
constexpr char GATE_EXIT_CMD[] = "smartparking/gate/exit/cmd";
constexpr char GATE_EXIT_STATE[] = "smartparking/gate/exit/state";
constexpr char LED_CMD[] = "smartparking/led/cmd";
constexpr char LED_STATE[] = "smartparking/led/state";
constexpr char CUSTOM_CMD[] = "smartparking/buzzer/cmd";
constexpr char CUSTOM_STATE[] = "smartparking/buzzer/state";
constexpr char DEVICE_STATUS[] = "smartparking/device/status";

class FakeGate : public IGate {
public:
    GateType::GateState state = GateType::GateState::CLOSED;
    bool failApply = false;
    bool omitErrorOnFail = false;
    const char* overrideError = nullptr;
    bool setErrorOnSuccess = false;
    int applyCount = 0;

    bool apply(GateType::GateAction action, const char*& outError) override {
        ++applyCount;
        outError = (setErrorOnSuccess && overrideError != nullptr) ? overrideError : nullptr;
        if (failApply) {
            if (overrideError != nullptr) {
                outError = overrideError;
            } else if (omitErrorOnFail) {
                outError = nullptr;
            } else {
                outError = "SERVO_NOT_READY";
            }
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

class FakeCommandHandler : public ICommandHandler {
public:
    const char* topic;
    int handleCount = 0;
    int initialStateCount = 0;
    uint32_t lastHandleNowMs = 0;
    uint32_t lastInitialNowMs = 0;
    std::string lastPayload;
    IMqttClient* mqtt = nullptr;

    explicit FakeCommandHandler(const char* cmdTopic, IMqttClient* client = nullptr)
        : topic(cmdTopic), mqtt(client) {}

    const char* commandTopic() const override {
        return topic;
    }

    bool canHandle(const char* incomingTopic) const override {
        return topic != nullptr
            && topic[0] != '\0'
            && incomingTopic != nullptr
            && std::strcmp(incomingTopic, topic) == 0;
    }

    void handle(const uint8_t* payload, size_t length, uint32_t nowMs) override {
        ++handleCount;
        lastHandleNowMs = nowMs;
        if (payload != nullptr && length > 0) {
            lastPayload.assign(reinterpret_cast<const char*>(payload), length);
        } else {
            lastPayload.clear();
        }
        if (mqtt != nullptr) {
            mqtt->publishRetained(CUSTOM_STATE, R"({"ok":true})");
        }
    }

    void publishInitialState(uint32_t nowMs) override {
        ++initialStateCount;
        lastInitialNowMs = nowMs;
        if (mqtt != nullptr) {
            mqtt->publishRetained(CUSTOM_STATE, R"({"state":"READY"})");
        }
    }
};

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
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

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
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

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
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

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
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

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
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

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
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

    dispatch(dispatcher, GATE_CMD, "{broken", 1);
    dispatch(dispatcher, GATE_CMD, R"({"action":"OPEN"})", 2);
    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"   ","action":"OPEN"})", 3);
    dispatch(dispatcher, LED_CMD, "{broken", 4);
    dispatch(dispatcher, LED_CMD, R"({"color":"RED"})", 5);
    dispatch(dispatcher, LED_CMD, R"({"cmd_id":"","color":"RED"})", 6);
    dispatch(dispatcher, "smartparking/unknown/cmd", R"({"cmd_id":"x","action":"OPEN"})", 7);
    dispatch(dispatcher, nullptr, R"({"cmd_id":"x","action":"OPEN"})", 8);
    dispatch(dispatcher, "", R"({"cmd_id":"x","action":"OPEN"})", 9);

    TEST_ASSERT_EQUAL_INT(0, gate.applyCount);
    TEST_ASSERT_EQUAL_INT(0, led.setCount);
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
}

void test_on_connected_subscribes_publishes_online_and_initial_states() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

    TEST_ASSERT_TRUE(dispatcher.onConnected(4200));

    TEST_ASSERT_EQUAL_UINT32(2, mqtt.subscribedTopics.size());
    TEST_ASSERT_EQUAL_STRING(GATE_CMD, mqtt.subscribedTopics[0].c_str());
    TEST_ASSERT_EQUAL_STRING(LED_CMD, mqtt.subscribedTopics[1].c_str());

    const std::vector<std::string> expectedEvents = {
        "SUB:smartparking/gate/cmd",
        "SUB:smartparking/led/cmd",
        "PUB:smartparking/device/status",
        "PUB:smartparking/gate/state",
        "PUB:smartparking/led/state"
    };
    TEST_ASSERT_EQUAL_UINT32(expectedEvents.size(), mqtt.events.size());
    for (size_t i = 0; i < expectedEvents.size(); ++i) {
        TEST_ASSERT_EQUAL_STRING(expectedEvents[i].c_str(), mqtt.events[i].c_str());
    }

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
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
        ICommandHandler* const handlers[] = {&gateController, &ledController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);
        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        mqtt.failSubscribeAt = 2;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
        ICommandHandler* const handlers[] = {&gateController, &ledController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);
        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        mqtt.failNextPublish = true;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
        ICommandHandler* const handlers[] = {&gateController, &ledController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);
        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
        TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());
    }
}

void test_multi_gate_and_led_routes_commands_and_initializes_all_handlers() {
    FakeGate entryGate;
    FakeGate exitGate;
    FakeLed statusLed;
    FakeMqttClient mqtt;

    GateController entryController({GATE_ENTRY_CMD, GATE_ENTRY_STATE}, entryGate, mqtt);
    GateController exitController({GATE_EXIT_CMD, GATE_EXIT_STATE}, exitGate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, statusLed, mqtt);
    ICommandHandler* const handlers[] = {&entryController, &exitController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 3, mqtt);

    TEST_ASSERT_TRUE(dispatcher.onConnected(50));
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.subscribedTopics.size());
    TEST_ASSERT_EQUAL_STRING(GATE_ENTRY_CMD, mqtt.subscribedTopics[0].c_str());
    TEST_ASSERT_EQUAL_STRING(GATE_EXIT_CMD, mqtt.subscribedTopics[1].c_str());
    TEST_ASSERT_EQUAL_STRING(LED_CMD, mqtt.subscribedTopics[2].c_str());

    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());
    TEST_ASSERT_EQUAL_STRING(GATE_ENTRY_STATE, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_EQUAL_STRING(GATE_EXIT_STATE, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_EQUAL_STRING(LED_STATE, mqtt.messages[3].topic.c_str());

    // Command to entry gate affects only entry gate
    dispatch(dispatcher, GATE_ENTRY_CMD, R"({"cmd_id":"entry-1","action":"OPEN"})", 200);
    TEST_ASSERT_EQUAL_INT(1, entryGate.applyCount);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateState::OPEN), static_cast<uint8_t>(entryGate.state));
    TEST_ASSERT_EQUAL_INT(0, exitGate.applyCount);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateState::CLOSED), static_cast<uint8_t>(exitGate.state));
    TEST_ASSERT_EQUAL_INT(0, statusLed.setCount);
    TEST_ASSERT_EQUAL_UINT32(5, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(GATE_ENTRY_STATE, mqtt.messages[4].topic.c_str());

    // Command to exit gate affects only exit gate
    dispatch(dispatcher, GATE_EXIT_CMD, R"({"cmd_id":"exit-1","action":"OPEN"})", 300);
    TEST_ASSERT_EQUAL_INT(1, entryGate.applyCount);
    TEST_ASSERT_EQUAL_INT(1, exitGate.applyCount);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateState::OPEN), static_cast<uint8_t>(exitGate.state));
    TEST_ASSERT_EQUAL_INT(0, statusLed.setCount);
    TEST_ASSERT_EQUAL_UINT32(6, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(GATE_EXIT_STATE, mqtt.messages[5].topic.c_str());

    // Command to LED affects only LED
    dispatch(dispatcher, LED_CMD, R"({"cmd_id":"led-1","color":"GREEN"})", 400);
    TEST_ASSERT_EQUAL_INT(1, entryGate.applyCount);
    TEST_ASSERT_EQUAL_INT(1, exitGate.applyCount);
    TEST_ASSERT_EQUAL_INT(1, statusLed.setCount);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(LedType::LedColor::GREEN), static_cast<uint8_t>(statusLed.color));
    TEST_ASSERT_EQUAL_UINT32(7, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(LED_STATE, mqtt.messages[6].topic.c_str());
}

void test_custom_command_handler_ocp_extensibility() {
    FakeGate gate;
    FakeMqttClient mqtt;
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    FakeCommandHandler customHandler(CUSTOM_CMD, &mqtt);
    ICommandHandler* const handlers[] = {&gateController, &customHandler};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

    TEST_ASSERT_TRUE(dispatcher.onConnected(900));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.subscribedTopics.size());
    TEST_ASSERT_EQUAL_STRING(CUSTOM_CMD, mqtt.subscribedTopics[1].c_str());
    TEST_ASSERT_EQUAL_INT(1, customHandler.initialStateCount);
    TEST_ASSERT_EQUAL_UINT32(900u, customHandler.lastInitialNowMs);
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(CUSTOM_STATE, mqtt.messages[2].topic.c_str());

    const char* customPayload = R"({"cmd_id":"buzz-1","mode":"BEEP"})";
    dispatch(dispatcher, CUSTOM_CMD, customPayload, 1250);
    TEST_ASSERT_EQUAL_INT(1, customHandler.handleCount);
    TEST_ASSERT_EQUAL_UINT32(1250u, customHandler.lastHandleNowMs);
    TEST_ASSERT_EQUAL_STRING(customPayload, customHandler.lastPayload.c_str());
    TEST_ASSERT_EQUAL_INT(0, gate.applyCount);
    TEST_ASSERT_EQUAL_UINT32(4, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(CUSTOM_STATE, mqtt.messages[3].topic.c_str());
}

void test_defensive_boundary_checks() {
    // 1. Null handler entry fails onConnected before subscribing anything
    {
        FakeGate gate;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        ICommandHandler* const handlers[] = {nullptr, &gateController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.subscribedTopics.size());
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());

        // handleCommand iterates past nullptr at index 0 for both unmatched and matching topics
        dispatch(dispatcher, "smartparking/other/cmd", R"({"cmd_id":"g0","action":"OPEN"})", 199);
        TEST_ASSERT_EQUAL_INT(0, gate.applyCount);
        dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"g1","action":"OPEN"})", 200);
        TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
    }

    // 2. Null or empty handler commandTopic() fails onConnected before subscribing
    const char* const invalidHandlerTopics[] = {nullptr, ""};
    for (const char* badTopic : invalidHandlerTopics) {
        FakeGate gate;
        FakeMqttClient mqtt;
        GateController validController({GATE_CMD, GATE_STATE}, gate, mqtt);
        FakeCommandHandler badHandler(badTopic);
        ICommandHandler* const handlers[] = {&validController, &badHandler};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.subscribedTopics.size());
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }

    // 3. Invalid deviceStatusTopic fails onConnected before subscribing
    for (const char* badStatusTopic : invalidHandlerTopics) {
        FakeGate gate;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        ICommandHandler* const handlers[] = {&gateController};
        CommandDispatcher dispatcher({badStatusTopic}, handlers, 1, mqtt);

        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.subscribedTopics.size());
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }

    // 4. Zero handlers with valid deviceStatusTopic still publishes ONLINE
    {
        FakeMqttClient mqtt;
        CommandDispatcher dispatcher({DEVICE_STATUS}, nullptr, 0, mqtt);
        TEST_ASSERT_TRUE(dispatcher.onConnected(300));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.subscribedTopics.size());
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
        TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING("ONLINE", doc["status"].as<const char*>());
        TEST_ASSERT_EQUAL_UINT32(300u, doc["uptime_ms"].as<uint32_t>());
    }

    // 5. Non-zero handlerCount with nullptr handlers array fails onConnected and ignores handleCommand
    {
        FakeMqttClient mqtt;
        CommandDispatcher dispatcher({DEVICE_STATUS}, nullptr, 1, mqtt);
        TEST_ASSERT_FALSE(dispatcher.onConnected(300));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
        dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"g1","action":"OPEN"})", 301);
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }

    // 6. GateController and LedController with null/empty stateTopic execute actuators without publishing Ack
    for (const char* badStateTopic : invalidHandlerTopics) {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, badStateTopic}, gate, mqtt);
        LedController ledController({LED_CMD, badStateTopic}, led, mqtt);
        ICommandHandler* const handlers[] = {&gateController, &ledController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

        TEST_ASSERT_TRUE(dispatcher.onConnected(400));
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size()); // only DEVICE_STATUS ONLINE

        dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"g-no-ack","action":"OPEN"})", 410);
        dispatch(dispatcher, LED_CMD, R"({"cmd_id":"l-no-ack","color":"RED"})", 420);
        TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateState::OPEN), static_cast<uint8_t>(gate.state));
        TEST_ASSERT_EQUAL_INT(1, led.setCount);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(LedType::LedColor::RED), static_cast<uint8_t>(led.color));
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    }
}

void test_duplicate_command_topic_fails_on_connected_before_subscribing() {
    FakeGate gate;
    FakeMqttClient mqtt;
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    FakeCommandHandler duplicateHandler(GATE_CMD, &mqtt);
    ICommandHandler* const handlers[] = {&gateController, &duplicateHandler};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

    TEST_ASSERT_FALSE(dispatcher.onConnected(100));
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.subscribedTopics.size());
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());
}

void test_whitespace_and_wildcard_topic_validation() {
    const char* const invalidPublishTopics[] = {
        "   ",
        "\t\n",
        "smartparking/+/state",
        "smartparking/#"
    };

    // Whitespace-only and wildcard topics rejected for deviceStatusTopic
    for (const char* badStatusTopic : invalidPublishTopics) {
        FakeGate gate;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        ICommandHandler* const handlers[] = {&gateController};
        CommandDispatcher dispatcher({badStatusTopic}, handlers, 1, mqtt);

        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());
    }

    // Whitespace-only handler commandTopic() fails onConnected before subscribing
    {
        FakeGate gate;
        FakeMqttClient mqtt;
        GateController validController({GATE_CMD, GATE_STATE}, gate, mqtt);
        FakeCommandHandler blankHandler("   ");
        ICommandHandler* const handlers[] = {&validController, &blankHandler};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());
    }

    // Whitespace-only incoming handleCommand topic is ignored
    {
        FakeGate gate;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        ICommandHandler* const handlers[] = {&gateController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 1, mqtt);

        dispatch(dispatcher, "   ", R"({"cmd_id":"g1","action":"OPEN"})", 150);
        TEST_ASSERT_EQUAL_INT(0, gate.applyCount);
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
    }

    // Whitespace-only and wildcard topics rejected for controller stateTopic (actuators apply, Ack skipped)
    for (const char* badStateTopic : invalidPublishTopics) {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, badStateTopic}, gate, mqtt);
        LedController ledController({LED_CMD, badStateTopic}, led, mqtt);
        ICommandHandler* const handlers[] = {&gateController, &ledController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

        TEST_ASSERT_TRUE(dispatcher.onConnected(200));
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size()); // ONLINE only

        dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"g-skip","action":"OPEN"})", 210);
        dispatch(dispatcher, LED_CMD, R"({"cmd_id":"l-skip","color":"RED"})", 220);
        TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateState::OPEN), static_cast<uint8_t>(gate.state));
        TEST_ASSERT_EQUAL_INT(1, led.setCount);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(LedType::LedColor::RED), static_cast<uint8_t>(led.color));
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    }

    // Wildcard MQTT subscribe filter on custom ICommandHandler is accepted by onConnected()
    {
        FakeMqttClient mqtt;
        FakeCommandHandler wildcardHandler("smartparking/+/cmd");
        ICommandHandler* const handlers[] = {&wildcardHandler};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 1, mqtt);

        TEST_ASSERT_TRUE(dispatcher.onConnected(300));
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.subscribedTopics.size());
        TEST_ASSERT_EQUAL_STRING("smartparking/+/cmd", mqtt.subscribedTopics[0].c_str());
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
        TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());
    }

    // Wildcard cmdTopic on exact-match GateController/LedController is rejected before subscribing
    const char* const wildcardCmdTopics[] = {"smartparking/+/cmd", "smartparking/#"};
    for (const char* wildcardTopic : wildcardCmdTopics) {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        GateController gateController({wildcardTopic, GATE_STATE}, gate, mqtt);
        LedController ledController({wildcardTopic, LED_STATE}, led, mqtt);

        TEST_ASSERT_NULL(gateController.commandTopic());
        TEST_ASSERT_NULL(ledController.commandTopic());
        TEST_ASSERT_FALSE(gateController.canHandle(wildcardTopic));
        TEST_ASSERT_FALSE(ledController.canHandle(wildcardTopic));

        ICommandHandler* const gateOnly[] = {&gateController};
        CommandDispatcher gateDispatcher({DEVICE_STATUS}, gateOnly, 1, mqtt);
        TEST_ASSERT_FALSE(gateDispatcher.onConnected(350));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());

        ICommandHandler* const ledOnly[] = {&ledController};
        CommandDispatcher ledDispatcher({DEVICE_STATUS}, ledOnly, 1, mqtt);
        TEST_ASSERT_FALSE(ledDispatcher.onConnected(350));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());
    }
}

void test_null_payload_with_zero_and_nonzero_length() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    FakeCommandHandler customHandler(CUSTOM_CMD, &mqtt);
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController, &customHandler};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 3, mqtt);

    // Non-null check: nullptr with length > 0 is blocked before reaching any handler
    dispatcher.handleCommand(CUSTOM_CMD, nullptr, 12, 500);
    TEST_ASSERT_EQUAL_INT(0, customHandler.handleCount);
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());

    // Valid 0-byte payload (nullptr, 0) reaches custom handler and is safely ignored by JSON controllers
    dispatcher.handleCommand(GATE_CMD, nullptr, 0, 510);
    dispatcher.handleCommand(LED_CMD, nullptr, 0, 520);
    TEST_ASSERT_EQUAL_INT(0, gate.applyCount);
    TEST_ASSERT_EQUAL_INT(0, led.setCount);
    TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());

    dispatcher.handleCommand(CUSTOM_CMD, nullptr, 0, 530);
    TEST_ASSERT_EQUAL_INT(1, customHandler.handleCount);
    TEST_ASSERT_EQUAL_UINT32(530u, customHandler.lastHandleNowMs);
    TEST_ASSERT_TRUE(customHandler.lastPayload.empty());
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
}

void test_prevalidation_atomicity_across_three_handlers() {
    // Duplicate commandTopic() at index 0 and index 2 fails before any subscribe or publish
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
        FakeCommandHandler duplicateAt2(GATE_CMD, &mqtt);
        ICommandHandler* const handlers[] = {&gateController, &ledController, &duplicateAt2};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 3, mqtt);

        TEST_ASSERT_FALSE(dispatcher.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.subscribedTopics.size());
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.messages.size());
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());
    }

    // Null handler in middle and at end fail pre-validation atomically; handleCommand skips nullptr safely
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
        ICommandHandler* const midNull[] = {&gateController, nullptr, &ledController};
        CommandDispatcher dMid({DEVICE_STATUS}, midNull, 3, mqtt);

        TEST_ASSERT_FALSE(dMid.onConnected(100));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());

        dispatch(dMid, "smartparking/unmatched/cmd", R"({"cmd_id":"u1","action":"OPEN"})", 110);
        dispatch(dMid, LED_CMD, R"({"cmd_id":"l1","color":"GREEN"})", 120);
        TEST_ASSERT_EQUAL_INT(1, led.setCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        mqtt.events.clear();
        ICommandHandler* const endNull[] = {&gateController, &ledController, nullptr};
        CommandDispatcher dEnd({DEVICE_STATUS}, endNull, 3, mqtt);
        TEST_ASSERT_FALSE(dEnd.onConnected(200));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());
    }

    // Whitespace-only (\v\f) at index 2 fails pre-validation atomically; embedded spaces in topic are allowed
    {
        FakeGate gate;
        FakeLed led;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
        FakeCommandHandler blankAt2("\v\f \t");
        ICommandHandler* const handlers[] = {&gateController, &ledController, &blankAt2};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 3, mqtt);

        TEST_ASSERT_FALSE(dispatcher.onConnected(300));
        TEST_ASSERT_EQUAL_UINT32(0, mqtt.events.size());
    }
}

void test_gate_out_error_normalization_prevents_dropped_ack() {
    const struct {
        bool omitError;
        const char* overrideError;
    } failCases[] = {
        {true, nullptr},
        {false, ""},
        {false, "   "},
        {false, "\t\r\n\v\f"}
    };

    for (const auto& tc : failCases) {
        FakeGate gate;
        gate.failApply = true;
        gate.omitErrorOnFail = tc.omitError;
        gate.overrideError = tc.overrideError;
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        ICommandHandler* const handlers[] = {&gateController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 1, mqtt);

        dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-norm-fail","action":"OPEN"})", 700);
        TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING("gate-norm-fail", doc["cmd_id"].as<const char*>());
        TEST_ASSERT_FALSE(doc["ok"].as<bool>());
        TEST_ASSERT_EQUAL_STRING("GATE_ERROR", doc["error"].as<const char*>());
    }

    // Non-empty error with surrounding spaces is preserved verbatim
    {
        FakeGate gate;
        gate.failApply = true;
        gate.overrideError = " SERVO_JAMMED ";
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        ICommandHandler* const handlers[] = {&gateController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 1, mqtt);

        dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-err-keep","action":"OPEN"})", 850);
        TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING("gate-err-keep", doc["cmd_id"].as<const char*>());
        TEST_ASSERT_FALSE(doc["ok"].as<bool>());
        TEST_ASSERT_EQUAL_STRING(" SERVO_JAMMED ", doc["error"].as<const char*>());
    }

    // Success with stale non-null outError normalizes error to null
    {
        FakeGate gate;
        gate.failApply = false;
        gate.setErrorOnSuccess = true;
        gate.overrideError = "STALE_ERROR";
        FakeMqttClient mqtt;
        GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
        ICommandHandler* const handlers[] = {&gateController};
        CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 1, mqtt);

        dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-norm-ok","action":"OPEN"})", 800);
        TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
        TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());

        JsonDocument doc;
        TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
        TEST_ASSERT_EQUAL_STRING("gate-norm-ok", doc["cmd_id"].as<const char*>());
        TEST_ASSERT_EQUAL_STRING("OPEN", doc["state"].as<const char*>());
        TEST_ASSERT_TRUE(doc["ok"].as<bool>());
        TEST_ASSERT_TRUE(doc["error"].isNull());
    }
}

void test_idempotent_commands_publish_ack() {
    FakeGate gate; // starts CLOSED
    FakeLed led;   // starts OFF
    FakeMqttClient mqtt;
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"gate-idem","action":"CLOSE"})", 100);
    dispatch(dispatcher, LED_CMD, R"({"cmd_id":"led-idem","color":"OFF"})", 200);

    TEST_ASSERT_EQUAL_INT(1, gate.applyCount);
    TEST_ASSERT_EQUAL_INT(1, led.setCount);
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(GATE_STATE, mqtt.messages[0].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("gate-idem", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("CLOSED", doc["state"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_TRUE(doc["error"].isNull());

    doc.clear();
    TEST_ASSERT_EQUAL_STRING(LED_STATE, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_EQUAL_STRING("led-idem", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("OFF", doc["color"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_TRUE(doc["error"].isNull());
}

void test_reconnect_after_state_change_publishes_current_states() {
    FakeGate gate;
    FakeLed led;
    FakeMqttClient mqtt;
    GateController gateController({GATE_CMD, GATE_STATE}, gate, mqtt);
    LedController ledController({LED_CMD, LED_STATE}, led, mqtt);
    ICommandHandler* const handlers[] = {&gateController, &ledController};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 2, mqtt);

    dispatch(dispatcher, GATE_CMD, R"({"cmd_id":"g-open","action":"OPEN"})", 1000);
    dispatch(dispatcher, LED_CMD, R"({"cmd_id":"l-red","color":"RED"})", 1100);
    mqtt.subscribedTopics.clear();
    mqtt.messages.clear();
    mqtt.events.clear();

    TEST_ASSERT_TRUE(dispatcher.onConnected(5000));
    TEST_ASSERT_EQUAL_UINT32(2, mqtt.subscribedTopics.size());
    TEST_ASSERT_EQUAL_UINT32(3, mqtt.messages.size());

    JsonDocument doc;
    TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[0].payload));
    TEST_ASSERT_EQUAL_STRING("ONLINE", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(5000u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_EQUAL_STRING(GATE_STATE, mqtt.messages[1].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[1].payload));
    TEST_ASSERT_TRUE(doc["cmd_id"].isNull());
    TEST_ASSERT_EQUAL_STRING("OPEN", doc["state"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_UINT32(5000u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_EQUAL_STRING(LED_STATE, mqtt.messages[2].topic.c_str());
    TEST_ASSERT_FALSE(deserializeJson(doc, mqtt.messages[2].payload));
    TEST_ASSERT_TRUE(doc["cmd_id"].isNull());
    TEST_ASSERT_EQUAL_STRING("RED", doc["color"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_UINT32(5000u, doc["uptime_ms"].as<uint32_t>());
}

void test_default_no_op_publish_initial_state() {
    class MinimalHandler : public ICommandHandler {
    public:
        const char* commandTopic() const override { return CUSTOM_CMD; }
        bool canHandle(const char* topic) const override {
            return topic != nullptr && std::strcmp(topic, CUSTOM_CMD) == 0;
        }
        void handle(const uint8_t* payload, size_t length, uint32_t nowMs) override {
            (void)payload;
            (void)length;
            (void)nowMs;
        }
    };

    MinimalHandler handler;
    FakeMqttClient mqtt;
    ICommandHandler* const handlers[] = {&handler};
    CommandDispatcher dispatcher({DEVICE_STATUS}, handlers, 1, mqtt);

    TEST_ASSERT_TRUE(dispatcher.onConnected(700));
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.subscribedTopics.size());
    TEST_ASSERT_EQUAL_STRING(CUSTOM_CMD, mqtt.subscribedTopics[0].c_str());
    TEST_ASSERT_EQUAL_UINT32(1, mqtt.messages.size());
    TEST_ASSERT_EQUAL_STRING(DEVICE_STATUS, mqtt.messages[0].topic.c_str());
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
    RUN_TEST(test_multi_gate_and_led_routes_commands_and_initializes_all_handlers);
    RUN_TEST(test_custom_command_handler_ocp_extensibility);
    RUN_TEST(test_defensive_boundary_checks);
    RUN_TEST(test_duplicate_command_topic_fails_on_connected_before_subscribing);
    RUN_TEST(test_whitespace_and_wildcard_topic_validation);
    RUN_TEST(test_null_payload_with_zero_and_nonzero_length);
    RUN_TEST(test_prevalidation_atomicity_across_three_handlers);
    RUN_TEST(test_gate_out_error_normalization_prevents_dropped_ack);
    RUN_TEST(test_idempotent_commands_publish_ack);
    RUN_TEST(test_reconnect_after_state_change_publishes_current_states);
    RUN_TEST(test_default_no_op_publish_initial_state);
    return UNITY_END();
}
