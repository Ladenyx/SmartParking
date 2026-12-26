<a id="readme-top"></a>

<div align="center">

[![Contributors][contributors-shield]][contributors-url]
[![Forks][forks-shield]][forks-url]
[![Stargazers][stars-shield]][stars-url]
[![Issues][issues-shield]][issues-url]
[![MIT License][license-shield]][license-url]

</div>

<br />
<div align="center">
  <a href="https://github.com/Ladenyx/SmartParking">
    <img src="docs/assets/logo.png" alt="SmartParking logo" width="80" height="80">
  </a>

  <h3 align="center">SmartParking</h3>

  <p align="center">
    ESP32 smart parking system over MQTT/TLS (EMQX Cloud Serverless) with a five-layer host-testable C++ firmware and a Node-RED Dashboard 2.0 baseline.
    <br />
    <a href="docs/">Explore the docs</a>
    ·
    <a href="https://github.com/Ladenyx/SmartParking/issues/new?labels=bug">Report bug</a>
    ·
    <a href="https://github.com/Ladenyx/SmartParking/issues/new?labels=enhancement">Request feature</a>
  </p>
</div>

<details>
  <summary>Table of contents</summary>
  <ol>
    <li>
      <a href="#about-the-project">About the project</a>
      <ul>
        <li><a href="#built-with">Built with</a></li>
        <li><a href="#repository-layout">Repository layout</a></li>
      </ul>
    </li>
    <li>
      <a href="#getting-started">Getting started</a>
      <ul>
        <li><a href="#prerequisites">Prerequisites</a></li>
        <li><a href="#hardware-wiring">Hardware wiring</a></li>
        <li><a href="#installation">Installation</a></li>
      </ul>
    </li>
    <li><a href="#usage">Usage</a></li>
    <li><a href="#roadmap">Roadmap</a></li>
    <li><a href="#contributing">Contributing</a></li>
    <li><a href="#license">License</a></li>
    <li><a href="#contact">Contact</a></li>
    <li><a href="#acknowledgments">Acknowledgments</a></li>
  </ol>
</details>

## About the project

![SmartParking dashboard screenshot](docs/assets/dashboard-preview.png)

SmartParking connects an ESP32 NodeMCU-32S parking model to a web dashboard through EMQX Cloud Serverless over MQTT/TLS (port `8883`). The `v1.0.0` baseline runs with Node-RED and FlowFuse Dashboard 2.0, while a custom TypeScript and PostgreSQL web platform is planned to replace Node-RED without changing the firmware or broker.

On the device side, the ESP32 reads slot occupancy with an HC-SR04 ultrasonic sensor, measures ambient light with an LDR MKE-S02, watches the gate entrance with an IR sensor, and drives an SG90 servo barrier, a WS2812B RGB status LED, and an active buzzer. The IR sensor and buzzer run inside a dedicated FreeRTOS task (`ObstacleGuard`), so gate obstacle alerts keep working when Wi-Fi or MQTT drops.

All device messages follow the seven-topic contract in [docs/contract/data-contract.md](docs/contract/data-contract.md): QoS 1 commands carry a `cmd_id` for acknowledgments, state topics use `retain: true`, and Birth/LWT payloads report `ONLINE` and `OFFLINE` status. In [backend/node-red/](backend/node-red/), Node-RED displays live readings, stores daily visit counts and parking durations (`localfilesystem`, `UTC+7`), sends one `ntfy` push alert when the ESP32 changes from `ONLINE` to `OFFLINE`, and handles read-only Vietnamese status questions through the Google Gemini API.

```text
ESP32 (HC-SR04, LDR, IR, Servo, LED, Buzzer)
      |
      | MQTT/TLS (port 8883)
      v
EMQX Cloud Serverless
      |
      | MQTT/TLS (port 8883)
      v
Node-RED + Dashboard 2.0 ---> ntfy (offline push alerts)
                         ---> Google Gemini API (read-only Q&A)
```

### Built with

[![C++][cpp-shield]][cpp-url]
[![ESP32][esp32-shield]][esp32-url]
[![PlatformIO][platformio-shield]][platformio-url]
[![EMQX][emqx-shield]][emqx-url]
[![Node-RED][nodered-shield]][nodered-url]
[![Node.js][nodejs-shield]][nodejs-url]
[![Google Gemini][gemini-shield]][gemini-url]
[![ntfy][ntfy-shield]][ntfy-url]

Firmware dependencies (`WiFiManager`, `PubSubClient`, `ArduinoJson`, `ESP32Servo`, `Adafruit NeoPixel`) are documented in [docs/architecture/tech-stack.md](docs/architecture/tech-stack.md) and [firmware/platformio.ini](firmware/platformio.ini). The planned TypeScript, PostgreSQL, and React stack is documented in [docs/architecture/web-platform-architecture.md](docs/architecture/web-platform-architecture.md).

### Repository layout

| Path | Role |
| --- | --- |
| `firmware/lib/iot_core/` | Hardware-free utilities (`Debouncer`, `ReconnectPolicy`, `TelemetryScheduler`). |
| `firmware/lib/parking_logic/` | Pure domain types and classifiers (`slot_logic`, `light_logic`, `gate_type`, `led_type`). |
| `firmware/lib/parking_protocol/` | JSON encode and decode logic (`ProtocolCodec`) matching the MQTT contract. |
| `firmware/lib/parking_app/` | Port interfaces and orchestration (`SlotTelemetry`, `LightTelemetry`, `GateController`, `LedController`, `CommandDispatcher`). |
| `firmware/src/` | Sensor, actuator, edge, and network drivers plus `main.cpp` as the Composition Root. |
| `firmware/test/` | 12 host-runnable Unity test suites (with fakes under `support/`). |
| `backend/node-red/` | Node-RED baseline (`flows.json`, `settings.js`, `.env.example`, Dashboard 2.0). |
| `docs/` | Architecture notes, GPIO pinout, MQTT data contract, and roadmaps. |

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Getting started

### Prerequisites

- PlatformIO CLI (or PlatformIO IDE for VS Code) to run native tests and flash the ESP32
- Node.js, npm, and `node-red` to run the Dashboard 2.0 backend
- An EMQX Cloud Serverless deployment (TLS port `8883`) and its root CA certificate
- Optional: an `ntfy` topic for disconnect alerts and a Google Gemini API key for the Q&A panel
- For hardware assembly: ESP32 NodeMCU-32S (CH340), HC-SR04, LDR MKE-S02, IR obstacle module, active buzzer MKE-M03, SG90 servo, WS2812B LED MKE-M22, 1 kOhm and 2 kOhm resistors, and a 5 V / 2 A adapter

### Hardware wiring

Pin assignments match [firmware/include/pins.h](firmware/include/pins.h) and [docs/architecture/hardware-pinout.md](docs/architecture/hardware-pinout.md):

| ESP32 pin | Connected component |
| --- | --- |
| `GPIO 32` | HC-SR04 `TRIG` |
| `GPIO 35` | HC-SR04 `ECHO` (via 1 kOhm / 2 kOhm voltage divider to ~3.3 V) |
| `GPIO 34` | LDR MKE-S02 `SIG` (`ADC1_CH6`) |
| `GPIO 33` | IR obstacle sensor `OUT` |
| `GPIO 25` | Active buzzer MKE-M03 `SIG` |
| `GPIO 18` | Servo SG90 `PWM` |
| `GPIO 19` | LED RGB WS2812B MKE-M22 `DIN` |

Disconnect the 5 V adapter wire from the ESP32 `VIN` pin whenever flashing over USB, and connect a shared `GND` between the ESP32 and the 5 V rail powering the servo and WS2812B LED.

### Installation

1. Clone the repository.
   ```bash
   git clone https://github.com/Ladenyx/SmartParking.git
   cd SmartParking
   ```

2. Create the local firmware secrets header (ignored by Git).
   ```bash
   cp firmware/include/secrets.example.h firmware/include/secrets.h
   ```
   Set `MQTT_HOST`, `MQTT_USER`, `MQTT_PASS`, and `EMQX_ROOT_CA` in `firmware/include/secrets.h`.

3. Install and configure the Node-RED backend.
   ```bash
   cd backend/node-red
   npm install
   cp .env.example .env
   ```
   Fill in the EMQX, `ntfy`, and Gemini variables in `.env` and place the EMQX CA certificate at the path assigned to `MQTT_CA_FILE`. Because `flows_cred.json` is excluded from Git, open the `EMQX SmartParking` broker node Security tab in Node-RED on first run, enter `${MQTT_USER}` and `${MQTT_PASS}`, and click Deploy.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Usage

Run the 12 firmware Unity test suites on your development machine (no ESP32 required):

```bash
cd firmware
pio test -e native
```

Compile and flash the ESP32 firmware:

```bash
cd firmware
pio run -e nodemcu-32s
pio run -e nodemcu-32s -t upload
```

On first boot, or when the saved network is unreachable, connect to the `SmartParking-Setup` Wi-Fi access point to enter Wi-Fi credentials through the `WiFiManager` captive portal.

Start the Node-RED backend and Dashboard 2.0:

```bash
cd backend/node-red
set -a && source .env && set +a
node-red -u .
```

The Node-RED editor runs at `http://localhost:1880` and Dashboard 2.0 runs at `http://localhost:1880/dashboard/overview`.

To test the backend without physical hardware, publish sample JSON messages to EMQX on TLS port `8883` using MQTTX following the payload schemas in [docs/contract/data-contract.md](docs/contract/data-contract.md).

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Roadmap

Completed baseline (`v1.0.0` and firmware refactor):

- [x] ESP32 firmware with local FreeRTOS IR obstacle guard, `WiFiManager` portal, and MQTT/TLS telemetry
- [x] Five-layer firmware refactor with 12 host-runnable Unity test suites
- [x] Node-RED backend with Dashboard 2.0, `localfilesystem` daily statistics, `ntfy` offline alerts, and Gemini Q&A

Planned web platform replacing Node-RED (details in [docs/architecture/web-platform-architecture.md](docs/architecture/web-platform-architecture.md) and [docs/management/plan/web-platform-roadmap.md](docs/management/plan/web-platform-roadmap.md)):

- [ ] Phase 1: TypeScript backend (Clean Architecture), PostgreSQL schema and migrations, EMQX MQTT/TLS bridge, and REST API
- [ ] Phase 2: React and TypeScript dashboard, live WebSocket or SSE updates, multi-slot grid, and history charts
- [ ] Phase 3: Interactive 2D parking map editor with pure `autoLayout`, internal session auth and RBAC (`ADMIN` and `OPERATOR`), and migration of `ntfy` and Gemini services
- [ ] Phase 4: Production Dockerfiles, HTTPS reverse proxy, GitHub Actions CI, and 24/7 container deployment

See [open issues](https://github.com/Ladenyx/SmartParking/issues) for tracked tasks and feature requests.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request. It covers the one-way layer boundaries, MQTT data contract rules, conventional commit prefixes, and pre-PR checks (`pio test -e native`, `git diff --check`).

Report security vulnerabilities privately and follow the credential rules described in [SECURITY.md](SECURITY.md). Never commit `.env`, `secrets.h`, `flows_cred.json`, or `*.crt` / `*.pem` certificates.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## License

Distributed under the MIT License. See [LICENSE](LICENSE) for the full text.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Contact

Maintainer: [@Ladenyx](https://github.com/Ladenyx)

Project link: [https://github.com/Ladenyx/SmartParking](https://github.com/Ladenyx/SmartParking)

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Acknowledgments

- [PlatformIO](https://platformio.org/)
- [EMQX Cloud](https://www.emqx.com/en/cloud)
- [Node-RED](https://nodered.org/) and [FlowFuse Dashboard 2.0](https://dashboard.flowfuse.com/)
- [ntfy](https://ntfy.sh/)
- [Google Gemini API](https://ai.google.dev/)
- [WiFiManager](https://github.com/tzapu/WiFiManager), [PubSubClient](https://github.com/knolleary/pubsubclient), [ArduinoJson](https://arduinojson.org/), [ESP32Servo](https://github.com/madhephaestus/ESP32Servo), and [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel)
- [Best-README-Template](https://github.com/othneildrew/Best-README-Template) and [Shields.io](https://shields.io/)

<p align="right">(<a href="#readme-top">back to top</a>)</p>

[contributors-shield]: https://img.shields.io/github/contributors/Ladenyx/SmartParking.svg?style=for-the-badge
[contributors-url]: https://github.com/Ladenyx/SmartParking/graphs/contributors
[forks-shield]: https://img.shields.io/github/forks/Ladenyx/SmartParking.svg?style=for-the-badge
[forks-url]: https://github.com/Ladenyx/SmartParking/network/members
[stars-shield]: https://img.shields.io/github/stars/Ladenyx/SmartParking.svg?style=for-the-badge
[stars-url]: https://github.com/Ladenyx/SmartParking/stargazers
[issues-shield]: https://img.shields.io/github/issues/Ladenyx/SmartParking.svg?style=for-the-badge
[issues-url]: https://github.com/Ladenyx/SmartParking/issues
[license-shield]: https://img.shields.io/github/license/Ladenyx/SmartParking.svg?style=for-the-badge
[license-url]: https://github.com/Ladenyx/SmartParking/blob/master/LICENSE
[cpp-shield]: https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white
[cpp-url]: https://isocpp.org/
[esp32-shield]: https://img.shields.io/badge/ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white
[esp32-url]: https://www.espressif.com/en/products/socs/esp32
[platformio-shield]: https://img.shields.io/badge/PlatformIO-FF7F00?style=for-the-badge&logo=platformio&logoColor=white
[platformio-url]: https://platformio.org/
[emqx-shield]: https://img.shields.io/badge/EMQX_MQTT-5E4EE3?style=for-the-badge&logo=mqtt&logoColor=white
[emqx-url]: https://www.emqx.com/en/cloud
[nodered-shield]: https://img.shields.io/badge/Node--RED-8F0000?style=for-the-badge&logo=nodered&logoColor=white
[nodered-url]: https://nodered.org/
[nodejs-shield]: https://img.shields.io/badge/Node.js-339933?style=for-the-badge&logo=nodedotjs&logoColor=white
[nodejs-url]: https://nodejs.org/
[gemini-shield]: https://img.shields.io/badge/Google_Gemini-8E75B2?style=for-the-badge&logo=googlegemini&logoColor=white
[gemini-url]: https://ai.google.dev/
[ntfy-shield]: https://img.shields.io/badge/ntfy-55A888?style=for-the-badge&logo=ntfy&logoColor=white
[ntfy-url]: https://ntfy.sh/
