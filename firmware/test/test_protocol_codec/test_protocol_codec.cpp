#include <unity.h>
#include <ArduinoJson.h>
#include <protocol_codec.h>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <stdint.h>

namespace {
constexpr uint8_t toUint8(ProtocolCodec::DecodeStatus status) {
    return static_cast<uint8_t>(status);
}

const uint8_t* toBytes(const char* text) {
    return reinterpret_cast<const uint8_t*>(text);
}
} // namespace

#define ASSERT_DECODE_STATUS_EQ(expected, actual) \
    TEST_ASSERT_EQUAL_UINT8(toUint8(expected), toUint8(actual))

void setUp() {}
void tearDown() {}

void test_encode_slot_state_empty_and_occupied() {
    char buf[ProtocolCodec::SLOT_STATE_BUF_SIZE];
    JsonDocument doc;

    TEST_ASSERT_TRUE(ProtocolCodec::encodeSlotState(SlotLogic::SlotStatus::EMPTY, 45.24f, 124500u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(3, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING("EMPTY", doc["status"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.2f, doc["distance_cm"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(124500u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_TRUE(ProtocolCodec::encodeSlotState(SlotLogic::SlotStatus::OCCUPIED, 8.26f, 200100u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(3, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING("OCCUPIED", doc["status"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 8.3f, doc["distance_cm"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(200100u, doc["uptime_ms"].as<uint32_t>());
}

void test_encode_slot_state_unknown_sets_distance_null() {
    char buf[ProtocolCodec::SLOT_STATE_BUF_SIZE];
    JsonDocument doc;

    TEST_ASSERT_TRUE(ProtocolCodec::encodeSlotState(SlotLogic::SlotStatus::UNKNOWN, 12.3f, 5000u, buf, sizeof(buf)));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"distance_cm\":null"));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(3, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", doc["status"].as<const char*>());
    TEST_ASSERT_TRUE(doc["distance_cm"].isNull());
    TEST_ASSERT_EQUAL_UINT32(5000u, doc["uptime_ms"].as<uint32_t>());
}

void test_encode_light_state() {
    char buf[ProtocolCodec::LIGHT_STATE_BUF_SIZE];
    JsonDocument doc;

    TEST_ASSERT_TRUE(ProtocolCodec::encodeLightState(72, 124510u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(2, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_UINT8(72, doc["light_pct"].as<uint8_t>());
    TEST_ASSERT_EQUAL_UINT32(124510u, doc["uptime_ms"].as<uint32_t>());
}

void test_encode_device_online() {
    char buf[ProtocolCodec::DEVICE_STATUS_BUF_SIZE];
    JsonDocument doc;

    TEST_ASSERT_TRUE(ProtocolCodec::encodeDeviceOnline(4200u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(2, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING("ONLINE", doc["status"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(4200u, doc["uptime_ms"].as<uint32_t>());
}

void test_encode_gate_state_startup_and_error() {
    char buf[ProtocolCodec::ACK_BUF_SIZE];
    JsonDocument doc;

    TEST_ASSERT_TRUE(ProtocolCodec::encodeGateState(GateType::GateState::CLOSED, nullptr, true, nullptr, 1000u, buf, sizeof(buf)));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"cmd_id\":null"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"error\":null"));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(5, doc.as<JsonObject>().size());
    TEST_ASSERT_TRUE(doc["cmd_id"].isNull());
    TEST_ASSERT_EQUAL_STRING("CLOSED", doc["state"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_TRUE(doc["error"].isNull());
    TEST_ASSERT_EQUAL_UINT32(1000u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_TRUE(ProtocolCodec::encodeGateState(GateType::GateState::OPEN, "gate-01", false, ProtocolCodec::ERR_INVALID_ACTION, 125100u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(5, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING("gate-01", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("OPEN", doc["state"].as<const char*>());
    TEST_ASSERT_FALSE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_STRING("INVALID_ACTION", doc["error"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(125100u, doc["uptime_ms"].as<uint32_t>());
}

void test_encode_led_state_startup_and_error() {
    char buf[ProtocolCodec::ACK_BUF_SIZE];
    JsonDocument doc;

    TEST_ASSERT_TRUE(ProtocolCodec::encodeLedState(LedType::LedColor::OFF, nullptr, true, nullptr, 2000u, buf, sizeof(buf)));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"cmd_id\":null"));
    TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"error\":null"));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(5, doc.as<JsonObject>().size());
    TEST_ASSERT_TRUE(doc["cmd_id"].isNull());
    TEST_ASSERT_EQUAL_STRING("OFF", doc["color"].as<const char*>());
    TEST_ASSERT_TRUE(doc["ok"].as<bool>());
    TEST_ASSERT_TRUE(doc["error"].isNull());
    TEST_ASSERT_EQUAL_UINT32(2000u, doc["uptime_ms"].as<uint32_t>());

    doc.clear();
    TEST_ASSERT_TRUE(ProtocolCodec::encodeLedState(LedType::LedColor::GREEN, "led-07", false, ProtocolCodec::ERR_INVALID_COLOR, 125600u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(5, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING("led-07", doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("GREEN", doc["color"].as<const char*>());
    TEST_ASSERT_FALSE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_STRING("INVALID_COLOR", doc["error"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(125600u, doc["uptime_ms"].as<uint32_t>());
}

void test_encode_fails_on_small_or_null_buffer() {
    char tiny[10];

    tiny[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeSlotState(SlotLogic::SlotStatus::EMPTY, 45.2f, 1000u, tiny, sizeof(tiny)));
    TEST_ASSERT_EQUAL_CHAR('\0', tiny[0]);
    TEST_ASSERT_FALSE(ProtocolCodec::encodeSlotState(SlotLogic::SlotStatus::EMPTY, 45.2f, 1000u, nullptr, ProtocolCodec::SLOT_STATE_BUF_SIZE));
    TEST_ASSERT_FALSE(ProtocolCodec::encodeSlotState(SlotLogic::SlotStatus::EMPTY, 45.2f, 1000u, tiny, 0));

    tiny[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeLightState(72, 1000u, tiny, sizeof(tiny)));
    TEST_ASSERT_EQUAL_CHAR('\0', tiny[0]);
    TEST_ASSERT_FALSE(ProtocolCodec::encodeLightState(72, 1000u, nullptr, ProtocolCodec::LIGHT_STATE_BUF_SIZE));
    TEST_ASSERT_FALSE(ProtocolCodec::encodeLightState(72, 1000u, tiny, 0));

    tiny[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeDeviceOnline(1000u, tiny, sizeof(tiny)));
    TEST_ASSERT_EQUAL_CHAR('\0', tiny[0]);
    TEST_ASSERT_FALSE(ProtocolCodec::encodeDeviceOnline(1000u, nullptr, ProtocolCodec::DEVICE_STATUS_BUF_SIZE));
    TEST_ASSERT_FALSE(ProtocolCodec::encodeDeviceOnline(1000u, tiny, 0));

    tiny[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeGateState(GateType::GateState::OPEN, "gate-01", true, nullptr, 1000u, tiny, sizeof(tiny)));
    TEST_ASSERT_EQUAL_CHAR('\0', tiny[0]);
    TEST_ASSERT_FALSE(ProtocolCodec::encodeGateState(GateType::GateState::OPEN, "gate-01", true, nullptr, 1000u, nullptr, ProtocolCodec::ACK_BUF_SIZE));
    TEST_ASSERT_FALSE(ProtocolCodec::encodeGateState(GateType::GateState::OPEN, "gate-01", true, nullptr, 1000u, tiny, 0));

    tiny[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeLedState(LedType::LedColor::RED, "led-01", true, nullptr, 1000u, tiny, sizeof(tiny)));
    TEST_ASSERT_EQUAL_CHAR('\0', tiny[0]);
    TEST_ASSERT_FALSE(ProtocolCodec::encodeLedState(LedType::LedColor::RED, "led-01", true, nullptr, 1000u, nullptr, ProtocolCodec::ACK_BUF_SIZE));
    TEST_ASSERT_FALSE(ProtocolCodec::encodeLedState(LedType::LedColor::RED, "led-01", true, nullptr, 1000u, tiny, 0));
}

void test_decode_gate_command_valid() {
    ProtocolCodec::GateCommand cmd{};

    const char* openJson = R"({"cmd_id":"gate-open-1","action":"OPEN"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::OK,
        ProtocolCodec::decodeGateCommand(toBytes(openJson), std::strlen(openJson), cmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(cmd.cmdId, "gate-open-1"));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateAction::OPEN), static_cast<uint8_t>(cmd.action));

    const char* closeJson = R"({"cmd_id":"gate-close-2","action":"CLOSE"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::OK,
        ProtocolCodec::decodeGateCommand(toBytes(closeJson), std::strlen(closeJson), cmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(cmd.cmdId, "gate-close-2"));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GateType::GateAction::CLOSE), static_cast<uint8_t>(cmd.action));
}

void test_decode_led_command_valid() {
    ProtocolCodec::LedCommand cmd{};

    const char* offJson = R"({"cmd_id":"led-off-1","color":"OFF"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::OK,
        ProtocolCodec::decodeLedCommand(toBytes(offJson), std::strlen(offJson), cmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(cmd.cmdId, "led-off-1"));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(LedType::LedColor::OFF), static_cast<uint8_t>(cmd.color));

    const char* redJson = R"({"cmd_id":"led-red-2","color":"RED"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::OK,
        ProtocolCodec::decodeLedCommand(toBytes(redJson), std::strlen(redJson), cmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(cmd.cmdId, "led-red-2"));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(LedType::LedColor::RED), static_cast<uint8_t>(cmd.color));

    const char* greenJson = R"({"cmd_id":"led-green-3","color":"GREEN"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::OK,
        ProtocolCodec::decodeLedCommand(toBytes(greenJson), std::strlen(greenJson), cmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(cmd.cmdId, "led-green-3"));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(LedType::LedColor::GREEN), static_cast<uint8_t>(cmd.color));
}

void test_decode_invalid_value_preserves_cmd_id() {
    ProtocolCodec::GateCommand gateCmd{};
    const char* badGateAction = R"({"cmd_id":"gate-bad-1","action":"CLOSED"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::INVALID_VALUE,
        ProtocolCodec::decodeGateCommand(toBytes(badGateAction), std::strlen(badGateAction), gateCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(gateCmd.cmdId, "gate-bad-1"));

    const char* missingGateAction = R"({"cmd_id":"gate-bad-2"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::INVALID_VALUE,
        ProtocolCodec::decodeGateCommand(toBytes(missingGateAction), std::strlen(missingGateAction), gateCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(gateCmd.cmdId, "gate-bad-2"));

    const char* nonStringGateAction = R"({"cmd_id":"gate-bad-3","action":123})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::INVALID_VALUE,
        ProtocolCodec::decodeGateCommand(toBytes(nonStringGateAction), std::strlen(nonStringGateAction), gateCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(gateCmd.cmdId, "gate-bad-3"));

    ProtocolCodec::LedCommand ledCmd{};
    const char* badLedColor = R"({"cmd_id":"led-bad-1","color":"BLUE"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::INVALID_VALUE,
        ProtocolCodec::decodeLedCommand(toBytes(badLedColor), std::strlen(badLedColor), ledCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(ledCmd.cmdId, "led-bad-1"));

    const char* missingLedColor = R"({"cmd_id":"led-bad-2"})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::INVALID_VALUE,
        ProtocolCodec::decodeLedCommand(toBytes(missingLedColor), std::strlen(missingLedColor), ledCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(ledCmd.cmdId, "led-bad-2"));

    const char* nonStringLedColor = R"({"cmd_id":"led-bad-3","color":99})";
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::INVALID_VALUE,
        ProtocolCodec::decodeLedCommand(toBytes(nonStringLedColor), std::strlen(nonStringLedColor), ledCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(ledCmd.cmdId, "led-bad-3"));
}

void test_decode_invalid_json_and_empty_inputs() {
    const char* broken = "{broken";
    const char* validJson = R"({"cmd_id":"id-1","action":"OPEN"})";
    const char* nullJson = "null";
    const char* arrayJson = "[1,2]";

    ProtocolCodec::GateCommand gateCmd{};
    ProtocolCodec::LedCommand ledCmd{};

    const struct {
        const uint8_t* payload;
        size_t length;
    } cases[] = {
        {toBytes(broken), std::strlen(broken)},
        {nullptr, 10},
        {toBytes(validJson), 0},
        {toBytes(nullJson), std::strlen(nullJson)},
        {toBytes(arrayJson), std::strlen(arrayJson)}
    };

    for (const auto& tc : cases) {
        std::strcpy(gateCmd.cmdId, "stale");
        ASSERT_DECODE_STATUS_EQ(
            ProtocolCodec::DecodeStatus::INVALID_JSON,
            ProtocolCodec::decodeGateCommand(tc.payload, tc.length, gateCmd)
        );
        TEST_ASSERT_EQUAL_CHAR('\0', gateCmd.cmdId[0]);

        std::strcpy(ledCmd.cmdId, "stale");
        ASSERT_DECODE_STATUS_EQ(
            ProtocolCodec::DecodeStatus::INVALID_JSON,
            ProtocolCodec::decodeLedCommand(tc.payload, tc.length, ledCmd)
        );
        TEST_ASSERT_EQUAL_CHAR('\0', ledCmd.cmdId[0]);
    }
}

void test_decode_missing_or_invalid_cmd_id() {
    char cmdId64[ProtocolCodec::MAX_CMD_ID_LEN + 1];
    std::memset(cmdId64, 'a', ProtocolCodec::MAX_CMD_ID_LEN);
    cmdId64[ProtocolCodec::MAX_CMD_ID_LEN] = '\0';

    char tooLongGate[128];
    std::snprintf(tooLongGate, sizeof(tooLongGate), R"({"cmd_id":"%s","action":"OPEN"})", cmdId64);

    char tooLongLed[128];
    std::snprintf(tooLongLed, sizeof(tooLongLed), R"({"cmd_id":"%s","color":"RED"})", cmdId64);

    const char* gateCases[] = {
        R"({"action":"OPEN"})",
        R"({"cmd_id":"","action":"OPEN"})",
        R"({"cmd_id":"   ","action":"OPEN"})",
        R"({"cmd_id":" \t\r\n ","action":"OPEN"})",
        R"({"cmd_id":123,"action":"OPEN"})",
        tooLongGate
    };
    ProtocolCodec::GateCommand gateCmd{};
    for (const char* json : gateCases) {
        std::strcpy(gateCmd.cmdId, "stale");
        ASSERT_DECODE_STATUS_EQ(
            ProtocolCodec::DecodeStatus::MISSING_CMD_ID,
            ProtocolCodec::decodeGateCommand(toBytes(json), std::strlen(json), gateCmd)
        );
        TEST_ASSERT_EQUAL_CHAR('\0', gateCmd.cmdId[0]);
    }

    const char* ledCases[] = {
        R"({"color":"RED"})",
        R"({"cmd_id":"","color":"RED"})",
        R"({"cmd_id":"   ","color":"RED"})",
        R"({"cmd_id":" \t\r\n ","color":"RED"})",
        R"({"cmd_id":123,"color":"RED"})",
        tooLongLed
    };
    ProtocolCodec::LedCommand ledCmd{};
    for (const char* json : ledCases) {
        std::strcpy(ledCmd.cmdId, "stale");
        ASSERT_DECODE_STATUS_EQ(
            ProtocolCodec::DecodeStatus::MISSING_CMD_ID,
            ProtocolCodec::decodeLedCommand(toBytes(json), std::strlen(json), ledCmd)
        );
        TEST_ASSERT_EQUAL_CHAR('\0', ledCmd.cmdId[0]);
    }

    // Boundary check: 63-char cmd_id (MAX_CMD_ID_LEN - 1) succeeds
    char cmdId63[ProtocolCodec::MAX_CMD_ID_LEN];
    std::memset(cmdId63, 'b', ProtocolCodec::MAX_CMD_ID_LEN - 1);
    cmdId63[ProtocolCodec::MAX_CMD_ID_LEN - 1] = '\0';

    char maxValidGate[128];
    std::snprintf(maxValidGate, sizeof(maxValidGate), R"({"cmd_id":"%s","action":"OPEN"})", cmdId63);
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::OK,
        ProtocolCodec::decodeGateCommand(toBytes(maxValidGate), std::strlen(maxValidGate), gateCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(gateCmd.cmdId, cmdId63));

    char maxValidLed[128];
    std::snprintf(maxValidLed, sizeof(maxValidLed), R"({"cmd_id":"%s","color":"GREEN"})", cmdId63);
    ASSERT_DECODE_STATUS_EQ(
        ProtocolCodec::DecodeStatus::OK,
        ProtocolCodec::decodeLedCommand(toBytes(maxValidLed), std::strlen(maxValidLed), ledCmd)
    );
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(ledCmd.cmdId, cmdId63));
}

void test_encode_slot_state_invalid_distance_sets_null() {
    char buf[ProtocolCodec::SLOT_STATE_BUF_SIZE];
    JsonDocument doc;

    const struct {
        SlotLogic::SlotStatus status;
        float distanceCm;
    } invalidCases[] = {
        {SlotLogic::SlotStatus::EMPTY, -5.0f},
        {SlotLogic::SlotStatus::OCCUPIED, NAN},
        {SlotLogic::SlotStatus::EMPTY, INFINITY},
        {SlotLogic::SlotStatus::EMPTY, -INFINITY}
    };

    for (const auto& tc : invalidCases) {
        doc.clear();
        TEST_ASSERT_TRUE(ProtocolCodec::encodeSlotState(tc.status, tc.distanceCm, 3000u, buf, sizeof(buf)));
        TEST_ASSERT_NOT_NULL(std::strstr(buf, "\"distance_cm\":null"));
        TEST_ASSERT_FALSE(deserializeJson(doc, buf));
        TEST_ASSERT_TRUE(doc["distance_cm"].isNull());
    }

    doc.clear();
    TEST_ASSERT_TRUE(ProtocolCodec::encodeSlotState(SlotLogic::SlotStatus::OCCUPIED, 0.0f, 3001u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_FALSE(doc["distance_cm"].isNull());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, doc["distance_cm"].as<float>());
}

void test_device_offline_payload() {
    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, ProtocolCodec::DEVICE_OFFLINE_PAYLOAD));
    TEST_ASSERT_EQUAL_UINT32(1, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING("OFFLINE", doc["status"].as<const char*>());
}

void test_encode_light_state_rejects_out_of_range() {
    char buf[ProtocolCodec::LIGHT_STATE_BUF_SIZE];
    JsonDocument doc;

    TEST_ASSERT_TRUE(ProtocolCodec::encodeLightState(0, 1000u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT8(0, doc["light_pct"].as<uint8_t>());

    doc.clear();
    TEST_ASSERT_TRUE(ProtocolCodec::encodeLightState(100, 2000u, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT8(100, doc["light_pct"].as<uint8_t>());

    const uint8_t invalidValues[] = {101, 255};
    for (uint8_t pct : invalidValues) {
        buf[0] = 'x';
        TEST_ASSERT_FALSE(ProtocolCodec::encodeLightState(pct, 3000u, buf, sizeof(buf)));
        TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);
    }
}

void test_encode_ack_rejects_invalid_contract_combinations() {
    char buf[ProtocolCodec::ACK_BUF_SIZE];

    const struct {
        const char* cmdId;
        bool ok;
        const char* error;
    } invalidCases[] = {
        {"cmd-1", true, "ERR"},
        {"cmd-1", true, ""},
        {"cmd-1", false, nullptr},
        {"cmd-1", false, ""},
        {"cmd-1", false, "   "},
        {"", true, nullptr},
        {"   ", true, nullptr}
    };

    for (const auto& tc : invalidCases) {
        buf[0] = 'x';
        TEST_ASSERT_FALSE(ProtocolCodec::encodeGateState(GateType::GateState::CLOSED, tc.cmdId, tc.ok, tc.error, 1000u, buf, sizeof(buf)));
        TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);

        buf[0] = 'x';
        TEST_ASSERT_FALSE(ProtocolCodec::encodeLedState(LedType::LedColor::OFF, tc.cmdId, tc.ok, tc.error, 1000u, buf, sizeof(buf)));
        TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);
    }
}

void test_encode_buffer_exact_fit_and_off_by_one() {
    char fullBuf[ProtocolCodec::DEVICE_STATUS_BUF_SIZE];
    TEST_ASSERT_TRUE(ProtocolCodec::encodeDeviceOnline(4200u, fullBuf, sizeof(fullBuf)));
    const size_t exactLen = std::strlen(fullBuf);

    char exactBuf[ProtocolCodec::DEVICE_STATUS_BUF_SIZE];
    exactBuf[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeDeviceOnline(4200u, exactBuf, exactLen));
    TEST_ASSERT_EQUAL_CHAR('\0', exactBuf[0]);

    TEST_ASSERT_TRUE(ProtocolCodec::encodeDeviceOnline(4200u, exactBuf, exactLen + 1));
    TEST_ASSERT_EQUAL_INT(0, std::strcmp(exactBuf, fullBuf));
}

void test_encode_gate_state_worst_case_fits_ack_buf() {
    char cmdId63[ProtocolCodec::MAX_CMD_ID_LEN];
    std::memset(cmdId63, 'z', ProtocolCodec::MAX_CMD_ID_LEN - 1);
    cmdId63[ProtocolCodec::MAX_CMD_ID_LEN - 1] = '\0';

    char buf[ProtocolCodec::ACK_BUF_SIZE];
    TEST_ASSERT_TRUE(ProtocolCodec::encodeGateState(
        GateType::GateState::CLOSED,
        cmdId63,
        false,
        "SERVO_NOT_READY",
        UINT32_MAX,
        buf,
        sizeof(buf)
    ));

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_UINT32(5, doc.as<JsonObject>().size());
    TEST_ASSERT_EQUAL_STRING(cmdId63, doc["cmd_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("CLOSED", doc["state"].as<const char*>());
    TEST_ASSERT_FALSE(doc["ok"].as<bool>());
    TEST_ASSERT_EQUAL_STRING("SERVO_NOT_READY", doc["error"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, doc["uptime_ms"].as<uint32_t>());

    char escapedCmdId63[ProtocolCodec::MAX_CMD_ID_LEN];
    std::memset(escapedCmdId63, '"', ProtocolCodec::MAX_CMD_ID_LEN - 1);
    escapedCmdId63[ProtocolCodec::MAX_CMD_ID_LEN - 1] = '\0';

    doc.clear();
    TEST_ASSERT_TRUE(ProtocolCodec::encodeGateState(
        GateType::GateState::CLOSED,
        escapedCmdId63,
        false,
        "SERVO_NOT_READY",
        UINT32_MAX,
        buf,
        sizeof(buf)
    ));
    TEST_ASSERT_FALSE(deserializeJson(doc, buf));
    TEST_ASSERT_EQUAL_STRING(escapedCmdId63, doc["cmd_id"].as<const char*>());
}

void test_encode_ack_rejects_out_of_range_enum() {
    char buf[ProtocolCodec::ACK_BUF_SIZE];

    buf[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeGateState(
        static_cast<GateType::GateState>(99),
        "gate-1",
        true,
        nullptr,
        1000u,
        buf,
        sizeof(buf)
    ));
    TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);

    buf[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeLedState(
        static_cast<LedType::LedColor>(99),
        "led-1",
        true,
        nullptr,
        1000u,
        buf,
        sizeof(buf)
    ));
    TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);
}

void test_encode_slot_state_rejects_out_of_range_enum() {
    char buf[ProtocolCodec::SLOT_STATE_BUF_SIZE];
    buf[0] = 'x';
    TEST_ASSERT_FALSE(ProtocolCodec::encodeSlotState(
        static_cast<SlotLogic::SlotStatus>(99),
        12.3f,
        1000u,
        buf,
        sizeof(buf)
    ));
    TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_encode_slot_state_empty_and_occupied);
    RUN_TEST(test_encode_slot_state_unknown_sets_distance_null);
    RUN_TEST(test_encode_slot_state_invalid_distance_sets_null);
    RUN_TEST(test_encode_slot_state_rejects_out_of_range_enum);
    RUN_TEST(test_encode_light_state);
    RUN_TEST(test_encode_light_state_rejects_out_of_range);
    RUN_TEST(test_encode_device_online);
    RUN_TEST(test_device_offline_payload);
    RUN_TEST(test_encode_gate_state_startup_and_error);
    RUN_TEST(test_encode_led_state_startup_and_error);
    RUN_TEST(test_encode_ack_rejects_invalid_contract_combinations);
    RUN_TEST(test_encode_ack_rejects_out_of_range_enum);
    RUN_TEST(test_encode_fails_on_small_or_null_buffer);
    RUN_TEST(test_encode_buffer_exact_fit_and_off_by_one);
    RUN_TEST(test_encode_gate_state_worst_case_fits_ack_buf);
    RUN_TEST(test_decode_gate_command_valid);
    RUN_TEST(test_decode_led_command_valid);
    RUN_TEST(test_decode_invalid_value_preserves_cmd_id);
    RUN_TEST(test_decode_invalid_json_and_empty_inputs);
    RUN_TEST(test_decode_missing_or_invalid_cmd_id);
    return UNITY_END();
}