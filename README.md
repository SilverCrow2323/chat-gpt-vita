# ChatGPT Vita

A native PlayStation Vita homebrew client for OpenAI services. Target: PS Vita 1000 OLED, firmware 3.65 Ensō, built with VitaSDK.

> **Status: feasibility / repository bootstrap.** This repository currently contains the initial engineering plan only. No application binary, authentication flow, network request, or VPK has yet been built or device-tested.

## Project goals

- Vita-native interface with embedded LuaJIT frontend and a native C/VitaSDK host.
- Direct Vita Wi-Fi connectivity to supported OpenAI API endpoints.
- Local conversation storage, streaming where supported, multilingual UI and completion notifications while the application is active.
- Reproducible MX Linux + VitaSDK builds and an installable VPK.

## Technical baseline

The current VitaSDK 2026.08 package channel lists LuaJIT 2.1.0, Mbed TLS 3.6.5, libcurl-mbedtls, libvita2d and Jansson. These are promising pinned dependency candidates; they still require an actual project build and device validation. The selected runtime is LuaJIT 2.1 embedded in the native executable, not an external Lua-player dependency.

## Important account and security distinction

A ChatGPT account/subscription is not automatically an OpenAI API credential. ChatGPT and API billing are separate. "Sign in with ChatGPT" is an identity integration available to participating applications; it is not a generally documented authorization grant for arbitrary clients to call the OpenAI API.

The initial supported integration target is the official OpenAI API. A user-provided API key is not bundled or shared by this project. OpenAI recommends that API keys not be deployed in client-side applications. A direct-to-OpenAI Vita client therefore has a material credential-exposure trade-off; this must be made explicit and reviewed before shipping credential entry. No undocumented ChatGPT web endpoints, cookie extraction, password collection, or fake OAuth will be used.

See [Authentication](docs/AUTHENTICATION.md) and [Feasibility](docs/FEASIBILITY.md).

## Repository map

- `app/lua/`: application UI, screens, services and locale packs.
- `native/`: VitaSDK host, API transport, credential handling, storage and Lua bridge.
- `docs/`: architecture, feasibility, security, build and subsystem decisions.
- `tests/`: host-side unit tests and fixtures.
- `tools/`: reproducible build and validation scripts.

The tree will be expanded as verified implementation milestones land.

## Build status

Not buildable yet. The local MX Linux workstation has not been inspected, and the repository has no CMake project or source code. See [Build guide](docs/BUILD.md).

## Roadmap

See [ROADMAP.md](ROADMAP.md). All completion claims must be backed by build logs, tests, or device verification.
