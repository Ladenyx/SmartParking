#pragma once

#include <ports.h>
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace TestFakes {

struct PublishedMessage {
    std::string topic;
    std::string payload;
};

class FakeDistanceSensor : public IDistanceSensor {
public:
    bool valid = true;
    float distanceCm = 45.24f;
    mutable int readCount = 0;

    bool readDistanceCm(float& outCm) const override {
        ++readCount;
        outCm = distanceCm;
        return valid;
    }
};

class FakeLightSensor : public ILightSensor {
public:
    uint16_t rawAdc = 1000;
    mutable int readCount = 0;

    uint16_t readRawAdc() const override {
        ++readCount;
        return rawAdc;
    }
};

class FakeMqttClient : public IMqttClient {
public:
    bool publishResult = true;
    bool failNextPublish = false;
    int failSubscribeAt = 0; // 1-based index of the subscribe call that fails; 0 = never
    std::vector<std::string> subscribedTopics;
    std::vector<PublishedMessage> messages;
    std::vector<std::string> events;

    bool publishRetained(const char* topic, const char* payload) override {
        const std::string topicStr = (topic != nullptr) ? topic : "";
        const std::string payloadStr = (payload != nullptr) ? payload : "";
        messages.push_back(PublishedMessage{topicStr, payloadStr});
        events.push_back("PUB:" + topicStr);
        if (failNextPublish) {
            failNextPublish = false;
            return false;
        }
        return publishResult;
    }

    bool subscribeCmd(const char* topic) override {
        const std::string topicStr = (topic != nullptr) ? topic : "";
        subscribedTopics.push_back(topicStr);
        events.push_back("SUB:" + topicStr);
        return failSubscribeAt == 0
            || static_cast<int>(subscribedTopics.size()) != failSubscribeAt;
    }

    size_t countForTopic(const char* topic) const {
        if (topic == nullptr) {
            return 0;
        }
        size_t count = 0;
        for (const auto& msg : messages) {
            if (msg.topic == topic) {
                ++count;
            }
        }
        return count;
    }

    const PublishedMessage* lastForTopic(const char* topic) const {
        if (topic == nullptr) {
            return nullptr;
        }
        for (size_t i = messages.size(); i > 0; --i) {
            if (messages[i - 1].topic == topic) {
                return &messages[i - 1];
            }
        }
        return nullptr;
    }
};

} // namespace TestFakes
