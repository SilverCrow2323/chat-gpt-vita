# Technical Feasibility Report

Date: 2026-12-04  
Repository: SilverCrow2323/chat-gpt-vita  
Target: PS Vita 1000 OLED, 3.65 Ensō, VitaSDK

## Executive result

The native homebrew application shell is feasible in principle. VitaSDK supplies the C toolchain, system APIs, CMake integration and VPK packaging. Vita-specific LuaJIT runtimes exist and demonstrate graphics, fonts and native integrations. Direct HTTPS is possible through Vita networking APIs or a compatible native transport, but certificate validation and current TLS compatibility must be proven on target hardware.

The largest product blocker is not rendering: it is the requested ChatGPT-account authentication model. OpenAI's current public "Sign in with ChatGPT" material describes identity sign-in for participating applications and separately authorized plan usage. It does not establish a general-purpose OAuth/PKCE flow for an arbitrary Vita homebrew client to obtain API access. ChatGPT and API billing are separate. The supported API integration is therefore the realistic target, subject to safe credential handling.

## Repository audit

- Public repository exists and is writable by the connected GitHub account.
- Default branch: main.
- Repository size: 0; GitHub reports the repository as empty.
- No source, assets, commits, build scripts, tags, VPK or release artifacts were present at audit time.

## Findings

### VitaSDK and packaging — feasible

VitaSDK documents a Linux toolchain, CMake integration, SELF generation and VPK packaging. It is the correct native foundation. Workstation installation is not yet verified.

### Lua frontend — feasible with an embedded runtime

Lua Player Plus Vita uses LuaJIT 2.1 with Lua 5.2 additions. LifeLua is another Vita LuaJIT implementation and advertises JSON, SQLite and socket features. Recommended direction: embed a pinned LuaJIT runtime in our own VitaSDK executable, adapting Vita-specific libraries only after license and build review. Do not make a separate interpreter VPK a dependency.

LuaJIT is not Lua 5.4. The project will document the selected dialect and avoid claiming Lua 5.4 compatibility.

### Networking — feasible, high verification requirement

VitaSDK exposes HTTP, sockets, network-control and SSL APIs. A maintained libcurl/Mbed TLS build may also be viable. The selected transport must verify certificate chains and hostnames. No production code may disable peer verification or silently accept invalid certificates. TLS 1.2/1.3 support on a stock 3.65 environment must be tested rather than assumed; compatibility helpers/plugins are not a mandatory dependency.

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
2. UI: LuaJIT 2.1 embedded in the application, not an external interpreter.
3. Network: HTTPS with strict TLS validation; transport selection pending a target-device test.
4. Integration: official OpenAI API, not private ChatGPT web endpoints.
5. Auth: no fake ChatGPT OAuth; API credential strategy must address client-side exposure.
6. Notifications: foreground completion first; no background promise.
7. No plugin is mandatory for the initial application.

## Evidence and references

- VitaSDK: https://vitasdk.org/
- VitaSDK networking APIs: https://docs.vitasdk.org/group__Net.html
- Lua Player Plus Vita: https://github.com/Rinnegatamante/lpp-vita
- LifeLua: https://github.com/HarommelRabbid/LifeLua
- Sign in with ChatGPT: https://help.openai.com/en/articles/20001410-sign-in-with-chatgpt
- ChatGPT/API billing separation: https://help.openai.com/en/articles/9039756-managing-billing-for-chatgpt-and-the-api-platform
- API key safety: https://help.openai.com/en/articles/5112595-best-practices-for-api-key-safety

## Verification still required

This report is a research audit, not a successful build or hardware test. No VitaSDK installation check, compiler run, network request, OAuth exchange, device test or VPK build has been performed.
