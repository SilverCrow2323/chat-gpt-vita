# Technical Feasibility Report

Date: 2026-12-04  
Repository: SilverCrow2323/chat-gpt-vita  
Target: PS Vita 1000 OLED, 3.65 Ensō, VitaSDK

## Executive result

The native homebrew application shell is feasible in principle. VitaSDK provides the C toolchain, system APIs, CMake integration and VPK packaging. The current supported VitaSDK 2026.08 package channel explicitly includes LuaJIT 2.1.0, Mbed TLS 3.6.5, libcurl-mbedtls, libvita2d and Jansson. This gives us a practical embedded-Lua and HTTPS dependency baseline. Actual compilation and target-device tests remain outstanding.

The largest product blocker is not rendering: it is the requested ChatGPT-account authentication model. OpenAI's current public "Sign in with ChatGPT" material describes identity sign-in for participating applications and separately authorized plan usage. It does not establish a general-purpose OAuth/PKCE flow for an arbitrary Vita homebrew client to obtain API access. ChatGPT and API billing are separate. The supported API integration is therefore the realistic target, subject to safe credential handling.

## Repository audit

- Public repository exists and is writable by the connected GitHub account.
- Default branch: main.
- Repository size: 0; GitHub reported the repository as empty at audit time.
- No source, assets, commits, build scripts, tags, VPK or release artifacts were present at audit time.
- Initial documentation has since been committed to main.

## Findings

### VitaSDK and packaging — feasible

VitaSDK documents a Linux toolchain, CMake integration, SELF generation and VPK packaging. Its 2026.08 release channel provides reproducible package snapshots. The actual developer workstation installation has not been inspected.

### Lua frontend — feasible; dependency identified

VitaSDK's 2026.08 package catalogue includes `luajit 2.1.0-1`. The chosen direction is to embed this LuaJIT runtime in our own VitaSDK executable, expose a narrow native C bridge and own the application lifecycle/rendering. The Vita-specific Lua Player Plus and LifeLua projects are useful prior art, not runtime dependencies.

This is LuaJIT 2.1 (Lua 5.1 language semantics with selected extensions), not Lua 5.4. The project will document the dialect and avoid claiming Lua 5.4 compatibility. Package availability is evidence of a maintained build candidate, not yet proof that the full app links or runs.

### Networking — feasible, high verification requirement

VitaSDK exposes HTTP, sockets, network-control and SSL APIs. Its 2026.08 package catalogue includes Mbed TLS 3.6.5 and libcurl-mbedtls. Preferred candidate: pinned libcurl built against Mbed TLS, with strict peer and hostname verification. Sony networking APIs remain a fallback to investigate. No production code may disable certificate verification or silently accept invalid certificates. TLS compatibility and CA trust on a stock 3.65 Vita must be tested; compatibility helpers/plugins are not a mandatory dependency.

### OpenAI authentication — requested flow not established

"Sign in with ChatGPT" is currently described as a participating-app identity feature. It can share basic identity and, for eligible participating integrations, separately authorize use of plan allowances. This is not equivalent to a general public OAuth grant for arbitrary third-party API clients. Google sign-in is an upstream identity method within OpenAI's own sign-in flow, not a credential the Vita app should collect.

OpenAI API calls use API authentication and API billing. A ChatGPT subscription does not generally imply API access. No API key will be bundled, shared across users, committed, or sent to logs.

OpenAI explicitly advises against deploying API keys in client-side applications. A locally entered key on the Vita remains exposed to a determined device owner or compromised homebrew environment. This conflicts with the strongest interpretation of "direct Vita-to-OpenAI" and "secure credential storage." A secure relay backend would protect the key but violates the no-server requirement. This trade-off must be resolved transparently before release; do not misrepresent local encryption as making a client-side secret unextractable.

### Notifications — foreground feasible; background uncertain

An in-app completion notice can be triggered by the authoritative terminal event in a supported streaming/non-streaming response. Native notification APIs must be tested. A taiHEN plugin cannot automatically keep a suspended user application executing or guarantee background network activity. Optional plugin work is deferred until a real gap is demonstrated.

### Localization — feasible with font constraints

External UTF-8 locale files and fallback are straightforward. Rendering CJK, Arabic and right-to-left text depends on font coverage, shaping and layout support. These are separate acceptance tests; translation files alone do not guarantee glyph rendering.

## Decisions

1. Native host: C + VitaSDK.
2. UI: embedded LuaJIT 2.1.0 from the VitaSDK 2026.08 package channel.
3. Rendering: native Vita host (candidate libvita2d) with Lua-controlled screens.
4. Network: libcurl-mbedtls 8.22.0 / Mbed TLS 3.6.5 candidate, strict TLS validation; target-device test pending.
5. JSON: Jansson 2.15.1 candidate from VitaSDK.
6. Integration: official OpenAI API, not private ChatGPT web endpoints.
7. Auth: no fake ChatGPT OAuth; API credential strategy must address client-side exposure.
8. Notifications: foreground completion first; no background promise.
9. No plugin is mandatory for the initial application.

## Evidence and references

- VitaSDK setup and release channel: https://vitasdk.org/
- VitaSDK 2026.08 package catalogue: https://vitasdk.org/vitasdk-web/packages.html
- VitaSDK networking APIs: https://docs.vitasdk.org/group__Net.html
- Lua Player Plus Vita: https://github.com/Rinnegatamante/lpp-vita
- LifeLua: https://github.com/HarommelRabbid/LifeLua
- Sign in with ChatGPT: https://help.openai.com/en/articles/20001410-sign-in-with-chatgpt
- ChatGPT/API billing separation: https://help.openai.com/en/articles/9039756-managing-billing-for-chatgpt-and-the-api-platform
- API key safety: https://help.openai.com/en/articles/5112595-best-practices-for-api-key-safety

## Verification still required

This report is a research audit, not a successful build or hardware test. No VitaSDK installation check, compiler run, network request, OAuth exchange, device test or VPK build has been performed.
