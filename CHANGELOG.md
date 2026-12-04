# Changelog

## Unreleased — 2026-12-04

- Added native SIWC authorization URL construction, callback parsing and registration binding.
- Added Vita CSPRNG-backed OAuth state, OIDC nonce, PKCE verifier/S256 challenge and UUIDv4 installation identity.
- Added atomic persistence and reuse of the installation host ID under `ux0:data/ChatGPTVita/host_id.txt`.
- Added authorization-code token form construction and exact plan-usage scope detection.
- Added host-side protocol, cryptography and host-ID persistence tests to CI.
- Added Vita Mbed TLS linkage and native file-manager linkage.
- Updated documentation to distinguish tested protocol primitives from the not-yet-connected browser, loopback listener, token transport, ID-token verification and API client.

## 2026-12-04 — Native shell build

- Added the VitaSDK CMake target, native C runtime, LuaJIT UI bridge and initial Lua interface.
- Added CI packaging and verified a successful VitaSDK VPK build (Title ID `CGVT00001`).
- This remains an early client milestone, not a complete ChatGPT client. Live sign-in, Responses API transport, streaming, conversation persistence, localization controls and notifications remain pending.


## 2026-12-04 — Native message composition

- Added a native Vita IME dialog bridge callable from the Lua frontend.
- Added UTF-8/UTF-16 conversion for message entry, including non-ASCII text.
- Wired CROSS in the new-chat screen to the system keyboard.
- Added append-only local draft storage at `ux0:data/ChatGPTVita/drafts.txt`.
- This is a draft composer only; it does not send prompts or claim to implement conversation history.


## 2026-12-04 — Vita HTTPS transport foundation

- Added the native SceHttp transport with HTTPS-only URL enforcement.
- Initialized NetCtl before Net, then SSL, HTTP and HTTPS modules with dedicated memory pools.
- Enabled server certificate, hostname, certificate validity period and known-CA verification; automatic redirects are disabled.
- Added bounded response reads and GET/POST entry points for the upcoming OIDC discovery, JWKS and token exchange layers.
- The transport compiles in the pinned VitaSDK CI build. Live OpenAI endpoint and console TLS compatibility remain unverified; no authentication request is wired yet.


## 2026-12-04 — SIWC loopback/browser flow

- Added a native loopback-only callback listener bound to 127.0.0.1 on a random high port.
- Added strict callback path parsing, OAuth callback query extraction and thread-safe listener state handoff.
- Added SIWC orchestration for PKCE/state/nonce, dynamic client registration parameters and system-browser launch.
- Added bounded HTTPS GET/POST transport and initialized Vita NetCtl/Net/SSL/HTTP modules in the documented order.
- VitaSDK CI builds and VPK packaging pass. Physical Vita browser suspension/resume, live TLS, token exchange and ID-token/JWKS verification remain untested or unimplemented; the flow is not yet exposed as a sign-in UI action.


## 2026-12-04 — SIWC sign-in and token verification

- Wired Settings to the official system-browser sign-in flow.
- Added HTTPS authorization-code exchange and strict token-response parsing, including the required direct plan-usage scope.
- Added RS256 ID-token verification against the official OIDC discovery document and JWKS, checking issuer, audience, expiry and nonce.
- Added refresh-token grant handling and verification of rotated ID tokens.
- Persisted only the non-secret issued client ID; access and refresh tokens remain in memory and are cleared on process exit.
- Build/test status: pending latest CI run. Physical Vita browser, callback and live TLS behavior still require console testing.


## 2026-12-04 — First interactive chat test build

- Connected the Settings screen to the official SIWC browser sign-in flow, including returning-client ID persistence, HTTPS token exchange, RS256/JWKS validation and refresh-token handling.
- Added Responses API requests using the authorized bearer token, GPT-6.2 Sol as the default model, bounded SSE streaming and `store:false`.
- Added live text rendering, local multi-turn context and an append-only local conversation history.
- Added English, Italian, Spanish, French, German and Portuguese UI settings.
- Added native Vita completion notifications and a persistent enable/disable setting; notifications are foreground-only.
- Host tests, LuaJIT syntax validation, VitaSDK build and VPK integrity verification passed. Physical Vita 1000 / 3.65 Ensō testing remains outstanding.


## 2026-12-04 — Authentication diagnostics and Vita UI contrast pass

- Replaced the generic sign-in startup error with the failing initialization stage and Vita error code, including SceNet, SceNetCtl, SceSsl, SceHttp, strict TLS setup, loopback socket/bind/listen and browser launch.
- Exposed token-exchange and callback validation failure stages in the UI instead of reporting a generic Wi-Fi/storage warning.
- Reworked the frontend to a deeper navy/charcoal palette with bright cyan focus, high-contrast text and subtle text shadow.
- Replaced the footer's text-only controller legend with native-drawn D-pad, Cross, Circle, Select and Start glyphs; removed misleading/nonfunctional button labels.
