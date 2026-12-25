#pragma once

#include <stddef.h>
#include <stdint.h>
#include <slot_logic.h>
#include <gate_type.h>
#include <led_type.h>

namespace ProtocolCodec {
constexpr size_t MAX_CMD_ID_LEN = 64;
constexpr size_t SLOT_STATE_BUF_SIZE = 128;
constexpr size_t LIGHT_STATE_BUF_SIZE = 96;
constexpr size_t DEVICE_STATUS_BUF_SIZE = 64;
constexpr size_t ACK_BUF_SIZE = 256;

constexpr char DEVICE_OFFLINE_PAYLOAD[] = "{\"status\":\"OFFLINE\"}";
constexpr char ERR_INVALID_ACTION[] = "INVALID_ACTION";
constexpr char ERR_INVALID_COLOR[] = "INVALID_COLOR";

enum class DecodeStatus : uint8_t {
    OK,
    INVALID_JSON,
    MISSING_CMD_ID,
    INVALID_VALUE
};

struct GateCommand {
    char cmdId[MAX_CMD_ID_LEN];
    GateType::GateAction action;
};

struct LedCommand {
    char cmdId[MAX_CMD_ID_LEN];
    LedType::LedColor color;
};

/// @brief Encode slot state payload (smartparking/slot/state) into outBuf.
bool encodeSlotState(
    SlotLogic::SlotStatus status,
    float distanceCm,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
);
/// @brief Encode light level payload (smartparking/light/state) into outBuf.
bool encodeLightState(
    uint8_t lightPct,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
);
/// @brief Encode device ONLINE birth message (smartparking/device/status) into outBuf.
bool encodeDeviceOnline(
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
);
/// @brief Encode gate state/ack payload (smartparking/gate/state) into outBuf.
bool encodeGateState(
    GateType::GateState state,
    const char* cmdId,
    bool ok,
    const char* error,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
);
/// @brief Encode LED state/ack payload (smartparking/led/state) into outBuf.
bool encodeLedState(
    LedType::LedColor color,
    const char* cmdId,
    bool ok,
    const char* error,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
);

/// @brief Decode gate command payload (smartparking/gate/cmd) into outCmd.
DecodeStatus decodeGateCommand(
    const uint8_t* payload,
    size_t length,
    GateCommand& outCmd
);
/// @brief Decode LED command payload (smartparking/led/cmd) into outCmd.
DecodeStatus decodeLedCommand(
    const uint8_t* payload,
    size_t length,
    LedCommand& outCmd
);
} // namespace ProtocolCodec