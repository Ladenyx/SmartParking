# Contributing to SmartParking

Thank you for your interest in contributing to SmartParking.

## Architecture Principles

Keep changes aligned with the repository's layered architecture and engineering habits:

- **One-way dependencies:** lower layers must never depend on or import higher layers. Invert control through interfaces or ports defined by the consumer layer, and avoid circular or sibling cross-dependencies.
- **Testability first:** keep pure domain rules, protocol codecs, policies, and application orchestration separate from hardware, network, database, and UI code so they run quickly in host unit tests.
- **Configuration at the top layer:** load environment variables, secrets, pin assignments, topic strings, and thresholds in the Composition Root (`firmware/src/main.cpp` or backend entrypoint) and pass typed config downward.
- **Small, readable units:** avoid speculative abstractions and respect Single Responsibility so adding slots, sensors, commands, or adapters stays localized.

### Firmware Layers (`firmware/`)

- `lib/iot_core/`: hardware-free utilities (`Debouncer`, `ReconnectPolicy`, `TelemetryScheduler`)
- `lib/parking_logic/`: pure domain types and classifiers
- `lib/parking_protocol/`: JSON encode/decode logic matching the MQTT data contract
- `lib/parking_app/`: port interfaces and application orchestration
- `src/`: hardware/network drivers and `src/main.cpp` (Composition Root)

## MQTT Data Contract

All payloads between the ESP32 and backend must follow [docs/contract/data-contract.md](docs/contract/data-contract.md):

- Use `snake_case` for JSON field names and `UPPERCASE` for enum values (for example, `"status": "EMPTY"`).
- Verify topic names, field types, QoS, and retain flags before changing publishers or subscribers.
- Update the contract documentation in the same pull request when modifying any message schema.

## Local Setup and Verification

### Firmware (`firmware/`)

Copy the secrets template for local hardware builds (never commit `secrets.h`):

```bash
cp firmware/include/secrets.example.h firmware/include/secrets.h
```

Run host unit tests and build the ESP32 target:

```bash
cd firmware
pio test -e native
pio run -e nodemcu-32s
```

### General Checks

Before opening a pull request, check for whitespace issues and confirm no credentials or local runtime files are staged:

```bash
git diff --check
git status
```

## Commit and Pull Request Guidelines

- Use conventional commit prefixes matching repository history: `feat:`, `fix:`, `refactor:`, `docs:`, `test:`, `chore:`, `ci:`.
- Write concise imperative commit summaries (for example, `refactor: extract command handler interface`).
- Keep pull requests focused on a single concern. Describe what changed, link related issues when applicable, and report the checks you ran (plus screenshots for dashboard changes or wiring photos for hardware changes).
- Never commit `.env`, `secrets.h`, `flows_cred.json`, `*.crt`, `*.pem`, or other local credentials.
