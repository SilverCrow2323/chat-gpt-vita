# ChatGPT Vita Roadmap

Status date: 2026-12-04

Legend: [ ] not started · [~] in progress · [x] verified complete

## M0 — Repository and feasibility

- [x] Confirm repository, permissions, default branch and initial state.
- [x] Record that the repository is empty and contains no prior implementation.
- [x] Research VitaSDK packaging/network APIs and existing Vita Lua runtimes.
- [x] Document the distinction between ChatGPT identity, ChatGPT plan usage and API credentials.
- [ ] Inspect the actual MX Linux workstation for VitaSDK, compiler, CMake and dependencies.
- [ ] Pin the selected LuaJIT source/version and prove a minimal embedded-runtime build.
- [ ] Verify TLS trust-store behavior and modern HTTPS compatibility on a real Vita 3.65 device.

## M1 — Native application shell

- [ ] Create VitaSDK CMake project, application metadata and LiveArea assets.
- [ ] Embed LuaJIT and implement a documented Lua/C host bridge.
- [ ] Implement Vita controls, focus navigation, text input and rendering.
- [ ] Produce and install a shell-test VPK on a Vita 1000.

## M2 — Transport and account configuration

- [ ] Select and pin a maintained HTTPS transport compatible with VitaSDK.
- [ ] Verify certificate-chain and hostname validation; fail closed on TLS errors.
- [ ] Implement user credential setup only after documenting the client-side key risk.
- [ ] Implement connection diagnostics and bounded timeouts.
- [ ] Verify a real, minimal OpenAI API request from the Vita.

## M3 — Chat

- [ ] Implement request/response lifecycle and authoritative completion detection.
- [ ] Implement incremental response rendering and cancellation.
- [ ] Add robust JSON parsing, error mapping and rate-limit handling.
- [ ] Persist local conversations and recover safely after restart.
- [ ] Add model discovery/selection only where supported by the API and account.

## M4 — Product quality

- [ ] Add English and Italian first, then the requested language packs.
- [ ] Add accessible text sizing, high contrast and OLED theme.
- [ ] Add conversation management, copy, regenerate and search where supported.
- [ ] Test long messages, low memory, Wi-Fi loss and interrupted requests.

## M5 — Notifications

- [ ] Implement in-app completion notification using the response's terminal event.
- [ ] Verify native notification facilities and foreground restrictions.
- [ ] Decide whether an optional taiHEN plugin is technically justified.
- [ ] Document that suspended applications cannot be assumed to run background network jobs.

## M6 — Release

- [ ] Clean release build and reproducible package.
- [ ] Test VPK install, launch, update and removal on target hardware.
- [ ] Security review, dependency/license audit and complete known-limitations list.
- [ ] Publish source, VPK, checksums and release notes.

## Release policy

A milestone is complete only when its acceptance test passes. A source tree is not a VPK; a successful compile is not a device test; a sign-in screen is not authentication; and an HTTP response is not proof of correct TLS validation.
