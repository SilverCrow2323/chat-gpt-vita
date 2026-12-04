# Changelog

## Unreleased — 2026-12-04

- Bootstrapped project documentation and technical feasibility report.
- Recorded empty-repository audit and initial architecture.
- Documented ChatGPT identity vs API credential/billing distinction.
- No application code, VPK, authentication or network functionality is implemented yet.

## 2026-12-04 — Native shell build

- Added the VitaSDK CMake target, native C runtime, LuaJIT UI bridge, and initial Lua interface.
- Added CI packaging and verified a successful VitaSDK VPK build (Title ID `CGVT00001`).
- This is a shell milestone, not the complete ChatGPT client. Authentication, API transport, streaming, persistence, localization controls, and notifications remain pending.
