#pragma once
#include <stdint.h>

namespace Secrets {
    // Thông tin EMQX Cloud Serverless
    constexpr const char* MQTT_HOST = "your-cluster.emqxsl.com";
    constexpr uint16_t MQTT_PORT = 8883;
    constexpr const char* MQTT_USER = "esp32_user";
    constexpr const char* MQTT_PASS = "your_password";
    // Chứng chỉ CA tải từ EMQX Cloud Serverless
    constexpr const char* EMQX_ROOT_CA = R"EOF(
    -----BEGIN CERTIFICATE-----
    PASTE_EMQX_CA_CERT_HERE
    -----END CERTIFICATE-----
    )EOF";
}