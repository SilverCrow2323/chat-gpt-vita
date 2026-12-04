# ChatGPT Vita Roadmap

Status date: 2026-12-04

Legend: [x] implemented and CI-verified · [~] implemented but requires target-device or live-service validation · [ ] pending

## M0 — Repository and feasibility

- [x] Confirm repository, permissions, default branch and initial state.
- [x] Research VitaSDK packaging and Lua runtime options.
- [x] Select official Sign in with ChatGPT open-source client flow.
- [x] Document the distinction between ChatGPT plan-powered API usage and ChatGPT website history.
- [ ] Verify a reproducible local build on MX Linux.
- [~] Verify system-browser launch and loopback callback on firmware 3.65.
- [~] Verify live TLS/JWKS validation on target hardware.

## M1 — Native application shell

- [x] Create VitaSDK CMake project and application metadata.
- [x] Embed LuaJIT and implement the native C/Lua rendering bridge.
- [x] Implement basic Vita controller navigation.
- [x] Integrate the native Vita IME keyboard with UTF-8 conversion for Lua.
- [x] Save drafts and local conversation history under ux0 storage.
- [x] Build and package VPKs in GitHub Actions.
- [ ] Install and test the VPK on a physical Vita 1000 OLED.

## M2 — Sign in with ChatGPT

- [x] Add testable SIWC authorization URL construction with official OSS parameters.
- [x] Add loopback callback query parsing and reject duplicate security-sensitive parameters.
- [x] Add OAuth state comparison and exact plan-usage scope detection.
- [x] Add host-side protocol, crypto, JSON and storage tests to CI.
- [x] Generate a UUIDv4 host ID and persist/reuse it under ux0:data/ChatGPTVita/host_id.txt.
- [x] Generate state, nonce, PKCE verifier and S256 challenge using the Vita system CSPRNG and Mbed TLS.
- [x] Implement loopback-only callback listener, random high port and system-browser launch orchestration.
- [x] Persist the non-secret issued SIWC client ID for returning sessions.
- [x] Implement HTTPS GET/POST transport with certificate, hostname, date and known-CA verification.
- [x] Implement authorization-code exchange and exact direct plan-usage scope enforcement.
- [x] Implement RS256 ID-token signature verification against OpenAI discovery/JWKS, issuer, audience, expiry and nonce checks.
- [x] Implement refresh-token grant handling and verification of rotated ID tokens.
- [~] Verify browser suspension/resume, callback delivery, live TLS and complete sign-in on physical Vita 3.65.
- [~] Validate refresh-token behavior against a real authorized account.
- [ ] Implement server-side token revocation.
- [x] Keep access and refresh tokens in RAM only; require sign-in again after process exit.

## M3 — Chat engine

- [x] Implement Responses API requests using the authorized bearer token.
- [x] Implement SSE delta parsing through response.completed.
- [x] Set store:false and use local conversation context/history.
- [x] Stream generated text to the Vita UI.
- [x] Add bounded request/response sizes and basic HTTP/SSE error handling.
- [~] Validate real Responses API compatibility, model access and streaming on physical Vita.
- [ ] Add cancellation, retry/backoff, rate-limit recovery and richer error details.
- [ ] Add model selection and capability discovery.

## M4 — Product quality

- [x] Add English (default), Italian, Spanish, French, German and Portuguese UI packs.
- [x] Add persistent language and completion-notification settings.
- [~] Apply high-contrast Vita UI and validate legibility on OLED hardware.
- [ ] Add multiple named conversations, search, copy and regenerate.
- [ ] Test long messages, low memory, Wi-Fi loss and interrupted requests.

## M5 — Notifications

- [x] Add native Vita completion notification after response.completed.
- [x] Add a Settings toggle for completion notifications.
- [~] Verify notification display on physical Vita.
- [ ] Evaluate whether an optional taiHEN plugin is justified.
- [x] Document foreground-only behavior; a suspended app cannot be assumed to run background network jobs.

## M6 — Release

- [x] Build VPK and verify package structure in CI.
- [ ] Test VPK install, launch, update and removal on target hardware.
- [ ] Security review, dependency/license audit and known-limitations review.
- [ ] Publish tested release VPK, checksums and release notes.

## Release policy

A successful compile is not a device test; a sign-in URL is not authentication; and an HTTP response is not proof of correct TLS validation. A release is final only after sign-in, a real Responses API exchange, history persistence and notifications are tested on the target Vita.
