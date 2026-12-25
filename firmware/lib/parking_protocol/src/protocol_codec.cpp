#include "protocol_codec.h"
#include <ArduinoJson.h>
#include <cmath>
#include <cstring>

namespace ProtocolCodec {
namespace {
bool isBlankString(const char* text) {
    if (text == nullptr) return true;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') {
            return false;
        }
    }
    return true;
}
void clearOutputBuffer(char* outBuf, size_t outSize) {
    if (outBuf != nullptr && outSize > 0) {
        outBuf[0] = '\0';
    }
}

bool serializeToBuffer(const JsonDocument& doc, char* outBuf, size_t outSize) {
    if (outBuf == nullptr || outSize == 0) {
        return false;
    }

    if (doc.overflowed() || measureJson(doc) + 1 > outSize) { // +1 for null terminator
        clearOutputBuffer(outBuf, outSize);
        return false;
    }

    serializeJson(doc, outBuf, outSize);
    return true;
}

bool encodeAck(
    const char* field,
    const char* value,
    const char* cmdId,
    bool ok,
    const char* error,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
) {
    if (field == nullptr || value == nullptr
        || (cmdId != nullptr && isBlankString(cmdId))
        || (ok && error != nullptr)
        || (!ok && isBlankString(error))) {
        clearOutputBuffer(outBuf, outSize);
        return false;
    }

    JsonDocument doc;
    doc["cmd_id"] = cmdId;
    doc[field] = value;
    doc["ok"] = ok;
    doc["error"] = error;
    doc["uptime_ms"] = uptimeMs;

    return serializeToBuffer(doc, outBuf, outSize);
}

DecodeStatus parseCommandEnvelope(
    const uint8_t* payload,
    size_t length,
    JsonDocument& outDoc,
    char* outCmdId,
    size_t cmdIdSize
) {
    if (payload == nullptr || length == 0) return DecodeStatus::INVALID_JSON;

    DeserializationError err = deserializeJson(outDoc, reinterpret_cast<const char*>(payload), length);
    if (err || !outDoc.is<JsonObject>()) return DecodeStatus::INVALID_JSON;

    if (!outDoc["cmd_id"].is<const char*>()) return DecodeStatus::MISSING_CMD_ID;
    const char* rawCmdId = outDoc["cmd_id"].as<const char*>();
    size_t len = std::strlen(rawCmdId);
    if (len == 0 || len >= cmdIdSize || isBlankString(rawCmdId)) {
        return DecodeStatus::MISSING_CMD_ID;
    }

    std::memcpy(outCmdId, rawCmdId, len + 1); // +1 for null terminator

    return DecodeStatus::OK;
}
} // namespace

bool encodeSlotState(
    SlotLogic::SlotStatus status,
    float distanceCm,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
) {
    if (status != SlotLogic::SlotStatus::EMPTY
        && status != SlotLogic::SlotStatus::OCCUPIED
        && status != SlotLogic::SlotStatus::UNKNOWN) {
        clearOutputBuffer(outBuf, outSize);
        return false;
    }

    JsonDocument doc;
    doc["status"] = SlotLogic::slotStatusToString(status);
    doc["uptime_ms"] = uptimeMs;

    if (status == SlotLogic::SlotStatus::UNKNOWN
        || !std::isfinite(distanceCm)
        || distanceCm < 0.0f) {
        doc["distance_cm"] = nullptr;
    } else {
        doc["distance_cm"] = SlotLogic::roundDistanceOneDecimal(distanceCm);
    }

    return serializeToBuffer(doc, outBuf, outSize);
}

bool encodeLightState(
    uint8_t lightPct,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
) {
    if (lightPct > 100) {
        clearOutputBuffer(outBuf, outSize);
        return false;
    }

    JsonDocument doc;
    doc["light_pct"] = lightPct;
    doc["uptime_ms"] = uptimeMs;

    return serializeToBuffer(doc, outBuf, outSize);
}

bool encodeDeviceOnline(
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
) {
    JsonDocument doc;
    doc["status"] = "ONLINE";
    doc["uptime_ms"] = uptimeMs;

    return serializeToBuffer(doc, outBuf, outSize);
}

bool encodeGateState(
    GateType::GateState state,
    const char* cmdId,
    bool ok,
    const char* error,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
) {
    if (state != GateType::GateState::OPEN
        && state != GateType::GateState::CLOSED) {
        clearOutputBuffer(outBuf, outSize);
        return false;
    }

    const char* stateStr = GateType::gateStateToString(state);
    return encodeAck("state", stateStr, cmdId, ok, error, uptimeMs, outBuf, outSize);
}

bool encodeLedState(
    LedType::LedColor color,
    const char* cmdId,
    bool ok,
    const char* error,
    uint32_t uptimeMs,
    char* outBuf,
    size_t outSize
) {
    if (color != LedType::LedColor::OFF
        && color != LedType::LedColor::RED
        && color != LedType::LedColor::GREEN) {
        clearOutputBuffer(outBuf, outSize);
        return false;
    }

    const char* colorStr = LedType::ledColorToString(color);
    return encodeAck("color", colorStr, cmdId, ok, error, uptimeMs, outBuf, outSize);
}

DecodeStatus decodeGateCommand(
    const uint8_t* payload,
    size_t length,
    GateCommand& outCmd
) {
    outCmd.cmdId[0] = '\0';

    JsonDocument doc;
    DecodeStatus status = parseCommandEnvelope(payload, length, doc, outCmd.cmdId, sizeof(outCmd.cmdId));
    if (status != DecodeStatus::OK) return status;

    if (!doc["action"].is<const char*>()) {
        return DecodeStatus::INVALID_VALUE;
    }

    const char* actionStr = doc["action"].as<const char*>();
    if (!GateType::parseGateAction(actionStr, outCmd.action)) {
        return DecodeStatus::INVALID_VALUE;
    }

    return DecodeStatus::OK;
}

DecodeStatus decodeLedCommand(
    const uint8_t* payload,
    size_t length,
    LedCommand& outCmd
) {
    outCmd.cmdId[0] = '\0';

    JsonDocument doc;
    DecodeStatus status = parseCommandEnvelope(payload, length, doc, outCmd.cmdId, sizeof(outCmd.cmdId));
    if (status != DecodeStatus::OK) return status;

    if (!doc["color"].is<const char*>()) {
        return DecodeStatus::INVALID_VALUE;
    }

    const char* colorStr = doc["color"].as<const char*>();
    if (!LedType::parseLedColor(colorStr, outCmd.color)) {
        return DecodeStatus::INVALID_VALUE;
    }

    return DecodeStatus::OK;
}
} // namespace ProtocolCodec