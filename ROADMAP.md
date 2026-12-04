# ChatGPT Vita Roadmap

Status date: 2026-12-04

Legend: [ ] not started · [~] in progress · [x] verified complete

## M0 — Repository and feasibility

- [x] Confirm repository, permissions, default branch and initial state.
- [x] Record initial empty-repository audit.
- [x] Research VitaSDK packaging/network APIs and Vita Lua runtime options.
- [x] Identify official Sign in with ChatGPT open-source client flow and plan-usage authorization.
- [x] Document distinction between native ChatGPT-plan-powered client and ChatGPT website/conversation history.
- [ ] Inspect MX Linux workstation for VitaSDK, compiler, CMake and dependencies.
- [ ] Verify Vita system-browser launch and loopback OAuth callback on firmware 3.65.
- [ ] Verify token storage and TLS/JWKS validation on target.

## M1 — Native application shell

- [ ] Create VitaSDK CMake project, application metadata and LiveArea assets.
- [ ] Embed LuaJIT and implement a documented Lua/C host bridge.
- [ ] Implement Vita controls, focus navigation, text input and rendering.
- [ ] Produce and install a shell-test VPK on a Vita 1000.

## M2 — Sign in with ChatGPT

- [ ] Implement stable per-installation `ext_agent_host_id`.
- [ ] Implement state, nonce, PKCE and documented dynamic client registration.
- [ ] Launch official system-browser authorization and receive loopback callback.
- [ ] Validate ID token, issuer, audience, nonce, signature and granted scopes.
- [ ] Obtain explicit ChatGPT plan-usage consent and handle denial/eligibility errors.
- [ ] Store/refresh/revoke tokens safely in native code.
- [ ] Verify successful sign-in with a real ChatGPT account on device.

## M3 — Chat engine

- [ ] Implement documented eligible Responses API request with authorized bearer token.
- [ ] Implement SSE/stream event parsing through `response.completed`.
- [ ] Implement cancellation, errors, rate limits and connection recovery.
- [ ] Persist local conversations; do not imply ChatGPT web history sync.
- [ ] Discover and present models/capabilities supported by the authorized plan flow.

## M4 — Product quality

- [ ] Add English and Italian first, then requested language packs.
- [ ] Add accessible text sizing, high contrast and OLED theme.
- [ ] Add conversation management, copy, regenerate and search where supported.
- [ ] Test long messages, low memory, Wi-Fi loss and interrupted requests.

## M5 — Notifications

- [ ] Implement in-app completion notification from `response.completed`.
- [ ] Verify native notification facilities and foreground restrictions.
- [ ] Decide whether an optional taiHEN plugin is technically justified.
- [ ] Document that suspended apps cannot be assumed to run background network jobs.

## M6 — Release

- [ ] Clean release build and reproducible package.
- [ ] Test VPK install, launch, update and removal on target hardware.
- [ ] Security review, dependency/license audit and complete known-limitations list.
- [ ] Publish source, VPK, checksums and release notes.

## Release policy

A milestone is complete only when its acceptance test passes. A source tree is not a VPK; a successful compile is not a device test; a sign-in screen is not authentication; and an HTTP response is not proof of correct TLS validation.
