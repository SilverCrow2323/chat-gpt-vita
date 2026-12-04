# Technical Feasibility Report

Date: 2026-12-04  
Repository: SilverCrow2323/chat-gpt-vita  
Target: PS Vita 1000 OLED, 3.65 Ensō, VitaSDK

## Executive result

The requested account-based experience has a documented official path: **Sign in with ChatGPT for open-source clients**, including optional permission to use the user's ChatGPT plan for eligible Responses API requests. This can remove the need for a personal API key in an eligible local open-source client. The earlier assessment that no such route was established is superseded by this specific open-source-client documentation.

This does not mean embedding the ChatGPT website or syncing the user's existing ChatGPT conversations. It authorizes a native client to make eligible Responses API requests against the user's plan, within OpenAI's eligibility and usage rules.

The principal Vita-specific feasibility question is now browser-to-loopback OAuth handoff on firmware 3.65, followed by secure token storage and supported API transport. These require implementation and physical-device tests.

## Repository audit

- Public repository exists and is writable by the connected GitHub account.
- Default branch: main.
- Repository was empty at initial audit; initial project documentation has since been committed.
- No application source, assets, build scripts, tags, VPK or release artifacts existed at initial audit.

## Findings

### Sign in with ChatGPT for open-source clients — documented path

OpenAI's current open-source client documentation describes a dynamic OAuth registration flow. On first sign-in, the client persists an opaque stable `ext_agent_host_id`, opens the system browser, creates fresh state/nonce/PKCE values, and asks the user to sign in and separately consent to ChatGPT plan usage. The loopback callback returns an authorization code, state and issued client ID. The client exchanges the code, validates tokens and scopes, stores credentials, and uses the access token for eligible Responses API requests. Later sign-ins reuse the saved client ID.

This is the selected authentication and inference route. Do not use the commercial website SIWC flow as a substitute: its eligibility and backend requirements differ.

### Product boundary

The authorized ChatGPT plan is not the ChatGPT website. The integration does not grant access to existing ChatGPT conversations or memory. The app must maintain its own local conversation history. Model availability, scopes, plan eligibility, usage limits and workspace controls are subject to OpenAI policy.

### Vita OAuth handoff — unresolved device test

The documented open-source flow uses a system browser and loopback callback. Need to verify VitaSDK browser launch, loopback listener behavior, browser redirect to local Vita process, port/path requirements and cancellation. If unsupported, do not invent a callback mechanism; investigate only documented alternatives.

### VitaSDK and packaging — feasible in principle

VitaSDK provides the C toolchain, system APIs, CMake integration and VPK packaging. The 2026.08 package channel lists LuaJIT 2.1.0, Mbed TLS 3.6.5, libcurl-mbedtls, libvita2d and Jansson. Actual workstation and target-device builds remain outstanding.

### Lua frontend — feasible; dependency identified

Embed LuaJIT 2.1 in the VitaSDK executable, expose a narrow native C bridge and own application lifecycle/rendering. LuaJIT 2.1 is not Lua 5.4. Vita Lua Player Plus and LifeLua are prior art, not runtime dependencies.

### Networking — feasible, high verification requirement

VitaSDK exposes HTTP, sockets, network-control and SSL APIs. Candidate dependencies include libcurl-mbedtls and Mbed TLS. Use strict certificate chain and hostname validation. No production code may disable verification. Test TLS, CA trust and modern endpoint compatibility on stock firmware 3.65.

### Credential storage

OAuth tokens are still sensitive credentials. Keep them entirely in native code, protect them at rest using the strongest documented Vita facilities available, use refresh/expiry/revocation handling from the official docs, and never log or expose them to Lua. Do not claim that local encryption defeats an attacker with full device access.

### Notifications — foreground feasible; background uncertain

Trigger in-app/native completion from the authoritative `response.completed` event. A taiHEN plugin cannot automatically keep a suspended user application executing or guarantee background network activity. Optional plugin deferred until a concrete gap is demonstrated.

### Localization — feasible with font constraints

External UTF-8 locale files and fallback are straightforward. CJK, Arabic shaping and RTL layout require separate font/rendering acceptance tests.

## Decisions

1. Native host: C + VitaSDK.
2. UI: embedded LuaJIT 2.1.
3. Authentication: official open-source Sign in with ChatGPT flow with separate plan-usage consent.
4. Inference: eligible Responses API requests using the authorized bearer token; no personal API key in the intended flow.
5. Browser: system browser + documented loopback callback, pending Vita hardware verification.
6. Networking: pinned HTTPS transport with strict TLS validation.
7. Local history only; no claim of ChatGPT web conversation sync.
8. Notifications: foreground completion first.
9. No plugin mandatory.

## Evidence and references

- Open-source SIWC overview: https://developers.openai.com/siwc/token-sharing-open-source
- SIWC quickstart: https://developers.openai.com/siwc/quickstart
- OpenAI SIWC developer cookbook: https://developers.openai.com/cookbook/articles/sign-in-with-chatgpt
- SIWC terms: https://openai.com/policies/sign-in-with-chatgpt-terms/
- VitaSDK: https://vitasdk.org/
- VitaSDK package catalogue: https://vitasdk.org/vitasdk-web/packages.html
- VitaSDK networking APIs: https://docs.vitasdk.org/group__Net.html
- Lua Player Plus Vita: https://github.com/Rinnegatamante/lpp-vita
- LifeLua: https://github.com/HarommelRabbid/LifeLua

## Verification still required

No VitaSDK installation check, compiler run, OAuth exchange, real Responses API request, device test or VPK build has been performed. This report records a documented route, not a working implementation.
