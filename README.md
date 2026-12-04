# ChatGPT Vita

A native PlayStation Vita homebrew client for OpenAI services. Target: PS Vita 1000 OLED, firmware 3.65 Ensō, built with VitaSDK.

> **Status: native shell VPK built successfully; full client still in development.** A VitaSDK CMake project, native vita2d runtime, LuaJIT-rendered interface, controller navigation, and automated VPK packaging workflow are now in the repository. The shell VPK was built and package-verified by GitHub Actions on 2026-12-04 (artifact: `ChatGPTVita.vpk`, Title ID `CGVT00001`). This shell is not yet a functional ChatGPT client: account sign-in, networking, streaming, local history, and notifications remain unimplemented and no build has yet been verified on hardware.

## Product direction

ChatGPT Vita is a native Vita interface with the familiar ChatGPT sign-in experience. The user signs in with their existing ChatGPT account through OpenAI's official **Sign in with ChatGPT** flow. For an eligible open-source client, the app can separately request permission to use the user's ChatGPT plan for supported Responses API requests. No personal API key should be required for that approved plan-usage path.

This is not a wrapper around the ChatGPT website and does not provide access to the user's existing ChatGPT web conversations or memory. It is a native chat client powered by the supported Responses API and the user's separately authorized plan usage.

## Current implementation\n\n- Native C entry point and vita2d drawing bridge.\n- LuaJIT owns the initial screen layout and visual rendering.\n- D-pad navigation between New Chat, History, and Settings; Cross opens a section; Circle returns; Select+Start exits.\n- CMake/VitaSDK VPK packaging and GitHub Actions artifact build.\n\n## Integration and constraints

- Follow OpenAI's **Sign in with ChatGPT — open-source client** registration and OAuth/PKCE flow.
- Generate and persist a stable per-device `ext_agent_host_id`.
- Open the system browser for official sign-in and plan-usage consent; receive the documented loopback callback.
- Validate OAuth state, PKCE, ID token, issuer, audience and granted scopes before saving credentials.
- Store tokens securely in the native layer; never expose them to Lua or logs.
- Send eligible inference requests using the authorized bearer token and documented Responses API contract.
- Request `store: false` and stream responses; detect the authoritative `response.completed` event.
- Do not scrape ChatGPT website cookies, automate passwords, call private web endpoints, or claim access to ChatGPT conversation history.

Eligibility, plan limits, registration policy and API capabilities are controlled by OpenAI and can change. If plan-usage consent is unavailable or denied, explain the reason; do not silently fall back to a paid API key.

See [Authentication](docs/AUTHENTICATION.md), [Feasibility](docs/FEASIBILITY.md) and [Notifications](docs/NOTIFICATIONS.md).

## Architecture

- Native C/VitaSDK host and Vita UI.
- Embedded LuaJIT frontend.
- Native OAuth/PKCE, loopback callback, token validation and protected storage.
- Native HTTPS transport and Responses API adapter.
- Local conversation persistence, separate from ChatGPT web history.

## Repository map

- `app/lua/`: application UI, screens, services and locale packs.
- `native/`: VitaSDK host, auth, network, storage and Lua bridge.
- `docs/`: architecture, feasibility, security, build and subsystem decisions.
- `tests/`: host-side unit tests and fixtures.
- `tools/`: reproducible build and validation scripts.

## Build status

Not buildable yet. The local MX Linux workstation has not been inspected, and the repository has no CMake project or application source code. See [Build guide](docs/BUILD.md).

## Roadmap

See [ROADMAP.md](ROADMAP.md). All completion claims must be backed by build logs, tests, or device verification.
