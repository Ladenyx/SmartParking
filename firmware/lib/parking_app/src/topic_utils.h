#pragma once

namespace TopicUtils {
inline bool isAsciiWhitespace(char ch) {
    return ch == ' '
        || ch == '\t'
        || ch == '\r'
        || ch == '\n'
        || ch == '\v'
        || ch == '\f';
}

/// @brief Return true when text is null, empty, or contains only ASCII whitespace.
inline bool isBlank(const char* text) {
    if (text == nullptr || text[0] == '\0') {
        return true;
    }

    for (const char* p = text; *p != '\0'; ++p) {
        if (!isAsciiWhitespace(*p)) {
            return false;
        }
    }
    return true;
}

/// @brief Return true when topic is non-null, non-empty, and has at least one non-whitespace character.
/// @note Allows MQTT subscription wildcards ('+', '#') for command filters and matching.
inline bool isValidTopic(const char* topic) {
    return !isBlank(topic);
}

/// @brief Return true when topic is non-blank and contains no '+' or '#' MQTT wildcards.
inline bool isValidExactTopic(const char* topic) {
    if (isBlank(topic)) {
        return false;
    }

    for (const char* p = topic; *p != '\0'; ++p) {
        if (*p == '+' || *p == '#') {
            return false;
        }
    }
    return true;
}

/// @brief Return true when topic is valid for publishing (non-blank and contains no '+' or '#' wildcards).
inline bool isValidPublishTopic(const char* topic) {
    return isValidExactTopic(topic);
}
} // namespace TopicUtils
