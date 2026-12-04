# ChatGPT Vita Roadmap

Status date: 2026-12-04

Legend: [ ] not started · [~] in progress · [x] verified complete

## M0 — Repository and feasibility

- [x] Confirm repository, permissions, default branch and initial state.
- [x] Research VitaSDK packaging and Lua runtime options.
- [x] Select official Sign in with ChatGPT open-source client flow.
- [x] Document the distinction between ChatGPT plan-powered API usage and ChatGPT website history.
- [ ] Inspect the MX Linux workstation and verify a reproducible local build.
- [ ] Verify system-browser launch and loopback callback on firmware 3.65.
- [ ] Verify TLS/JWKS validation and protected token storage on target hardware.

## M1 — Native application shell

- [x] Create VitaSDK CMake project and application metadata.
- [x] Embed LuaJIT and implement the native C/Lua rendering bridge.
- [x] Implement basic Vita controller navigation.
- [x] Integrate the native Vita IME keyboard with UTF-8 conversion for Lua.
- [x] Save composed message drafts to ux0 storage (not yet a conversation history).
- [x] Build and package a shell VPK in GitHub Actions.
- [ ] Install and test the shell VPK on a physical Vita 1000.

## M2 — Sign in with ChatGPT

- [x] Add testable SIWC authorization URL construction with official OSS parameters.
- [x] Add loopback callback query parsing and reject duplicate security-sensitive parameters.
- [x] Add OAuth state comparison and exact plan-usage scope detection.
- [x] Add host-side protocol tests to CI.
- [x] Generate a UUIDv4 host ID and persist/reuse it under `ux0:data/ChatGPTVita/host_id.txt`.
- [x] Generate state, nonce, PKCE verifier and S256 challenge using the Vita system CSPRNG and Mbed TLS.
- [x] Implement loopback-only callback listener, random high port and official system-browser launch orchestration (VitaSDK CI build passes).
- [ ] Verify browser suspension/resume and callback delivery on physical Vita 3.65.
- [x] Build and test the form-encoded authorization-code exchange body with exact callback URI and resource.
- [x] Add native SceHttp HTTPS GET/POST transport with initialized NetCtl/Net/SSL/HTTP stack and strict certificate/hostname/date/known-CA checks (VitaSDK CI build passes).
- [ ] Verify live TLS requests to OpenAI endpoints on physical Vita 3.65.
- [ ] Send the token exchange over verified HTTPS.
- [ ] Validate ID-token signature/JWKS, issuer, audience, expiry and nonce.
- [x] Validate callback errors, registration binding and exact plan-usage scope presence in the protocol core.
- [ ] Parse token responses and enforce granted scope before inference.
- [ ] Store, refresh and revoke credentials safely in native code.
- [ ] Verify complete sign-in with a real account on physical Vita hardware.

## M3 — Chat engine

- [ ] Implement eligible Responses API requests using the authorized bearer token.
- [ ] Implement SSE parsing through `response.completed`.
- [ ] Implement cancellation, errors, rate limits and connection recovery.
- [ ] Persist local conversations; never imply ChatGPT web-history synchronization.
- [ ] Discover and present models/capabilities supported by the authorized plan flow.

## M4 — Product quality

- [ ] Add English and Italian, followed by additional language packs.
- [ ] Add accessible text sizing, high contrast and OLED theme.
- [ ] Add conversation management, copy, regenerate and search where supported.
- [ ] Test long messages, low memory, Wi-Fi loss and interrupted requests.

## M5 — Notifications

- [ ] Implement in-app completion notification from `response.completed`.
- [ ] Verify native notification facilities and foreground restrictions.
- [ ] Evaluate whether an optional taiHEN plugin is technically justified.
- [ ] Document that suspended apps cannot be assumed to run background network jobs.

## M6 — Release

- [ ] Clean release build and reproducible package.
- [ ] Test VPK install, launch, update and removal on target hardware.
- [ ] Security review, dependency/license audit and known-limitations list.
- [ ] Publish source, VPK, checksums and release notes.

## Release policy

A milestone is complete only when its acceptance test passes. A successful compile is not a device test; a sign-in URL is not authentication; and an HTTP response is not proof of correct TLS validation.
