# ChatGPT Vita

A native PlayStation Vita client for OpenAI's supported ChatGPT account and Responses API integration.

**Target:** PS Vita 1000 OLED · firmware 3.65 Ensō · VitaSDK · LuaJIT frontend + native C services.

## Current status

The repository contains a successfully built VitaSDK shell VPK and an initial, host-testable Sign in with ChatGPT (SIWC) protocol core.

- Native C entry point, vita2d renderer and LuaJIT frontend.
- Basic D-pad / Cross / Circle navigation.
- Native Vita software keyboard exposed to Lua, including UTF-8/UTF-16 input conversion.
- Local message drafts and conversation history under `ux0:data/ChatGPTVita/`.
- Native SceHttp HTTPS GET/POST and authenticated SSE streaming transport with server-certificate, hostname, certificate-date and known-CA verification enabled.
- Settings-screen sign-in using the official ChatGPT system-browser OAuth flow, loopback-only callback listener, PKCE/state/nonce validation and token exchange.
- RS256 ID-token signature verification against OpenAI's OIDC discovery/JWKS, with issuer, audience, expiry and nonce checks.
- Refresh-token grant support; access and refresh tokens stay in RAM, while the non-secret issued client ID is persisted for later sign-ins.
- SIWC authorization URL construction using the documented open-source client parameters.
- Vita CSPRNG-backed state, nonce, PKCE verifier/S256 challenge and UUIDv4 installation host ID.
- Persistent installation host ID stored under `ux0:data/ChatGPTVita/host_id.txt`.
- Strict loopback callback parsing, duplicate security-parameter rejection, state/registration binding and form-encoded token-exchange body.
- Exact plan-usage scope detection and host-side protocol/crypto/storage/JSON tests in GitHub Actions.
- Responses API chat using `gpt-6.2-sol` by default, streaming text deltas and `store:false`.
- Local multi-turn context and archived conversation history; no ChatGPT web history or Memory access.
- Settings localization: English (default), Italian, Spanish, French, German and Portuguese.
- Native Vita completion notifications with a Settings toggle (foreground app only).

**Remaining work:** physical Vita browser suspension/resume and live TLS verification, token revocation, richer conversation management, and final UI polish. Completion notifications require the app to remain active; Vita cannot run this request loop as a background service yet. Access and refresh tokens are intentionally kept in RAM, so the user must sign in again after closing the app. The complete sign-in and chat flow has not yet been tested on physical Vita hardware.

## Sign in with ChatGPT

The intended sign-in route is OpenAI's official **Sign in with ChatGPT for open-source clients** flow. Eligible users can separately authorize use of their ChatGPT plan for supported Responses API requests. The flow does not require the user to paste a personal API key when the integration is eligible and approved.

This is a native client, not an embedded ChatGPT website. It does **not** read or synchronize existing ChatGPT web conversations or Memory. Chat history is stored locally by this application. API requests set `store:false`.

Official protocol references:
- https://developers.openai.com/siwc/token-sharing-open-source
- https://developers.openai.com/siwc/token-sharing-open-source/sign-in
- https://developers.openai.com/siwc/token-sharing-open-source/token-reference
- https://developers.openai.com/siwc/token-sharing-open-source/errors-and-recovery

## Build

The pinned VitaSDK GitHub Actions workflow builds `ChatGPTVita.vpk` and verifies the package. Host-side SIWC protocol tests are run first.

For local build instructions, see [docs/BUILD.md](docs/BUILD.md).

## Repository layout

- `src/`: VitaSDK entry point and Lua bridge.
- `assets/`: Lua frontend assets.
- `native/auth/`: native Sign in with ChatGPT protocol core.
- `tests/`: host-side tests.
- `docs/`: architecture, authentication, feasibility, networking and release notes.

## Security rules

- Never collect ChatGPT passwords or scrape browser cookies.
- Never call private ChatGPT website endpoints.
- Never log authorization codes, access tokens, refresh tokens or ID tokens.
- Never treat an ID token alone as permission to use a ChatGPT plan; check the granted `chatgpt.tokens.use.direct` scope.
- Never silently switch to a personal API key or another billing route.
- Keep OAuth client registration IDs account/workspace-specific and the `ext_agent_host_id` stable per Vita installation.
- Do not claim hardware support until tested on the target device.

See [ROADMAP.md](ROADMAP.md) for milestone status.
