# Security Policy

## Supported Versions

| Version | Supported |
| --- | --- |
| `master` | Yes |
| `v1.x` | Yes |

## Reporting a Vulnerability

Please **do not** report security vulnerabilities through public GitHub issues, discussions, or pull requests.

Instead, please report them privately using GitHub Security Advisories / Private Vulnerability Reporting on this repository (once enabled under the **Security** tab), or by contacting the repository maintainer (`@Ladenyx`) privately.

When reporting a vulnerability, please include:

- A description of the issue and potential impact
- Affected component (ESP32 firmware, Node-RED backend, MQTT contract, or upcoming web platform)
- Steps to reproduce or a minimal proof of concept

You can expect an acknowledgment as soon as possible, and we will coordinate disclosure after a fix is available.

## Secrets and Credential Hygiene

SmartParking integrates with external services and physical hardware. Never commit real credentials or certificates to this repository:

- **EMQX Cloud TLS:** broker hostname, username, password, and CA certificate (`firmware/include/secrets.h`, `backend/node-red/emqxsl-ca.crt`, `backend/node-red/flows_cred.json`)
- **Wi-Fi credentials:** configured at runtime via the WiFiManager captive portal
- **Push alerts (`ntfy`):** private topic names and access tokens (`backend/node-red/.env`)
- **Google Gemini API:** API keys (`backend/node-red/.env`)
- **Web platform (upcoming):** PostgreSQL credentials and session secrets

Use the provided example templates (`firmware/include/secrets.example.h`, `backend/node-red/.env.example`) for local setup. If you accidentally expose a credential, rotate or revoke it immediately on the issuing service before removing it from Git.
