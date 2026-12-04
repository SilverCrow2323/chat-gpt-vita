# Changelog

## Unreleased — 2026-12-04

- Added a native, host-testable Sign in with ChatGPT protocol core.
- Added documented authorization URL construction for first-time dynamic registration and returning client IDs.
- Added strict loopback callback query parsing, duplicate recognized-parameter rejection, OAuth state comparison and plan-usage scope detection.
- Added host-side SIWC protocol tests to GitHub Actions before the VitaSDK build.
- Corrected README, authentication documentation and roadmap to distinguish implemented protocol primitives from the still-pending live OAuth flow.

## 2026-12-04 — Native shell build

- Added the VitaSDK CMake target, native C runtime, LuaJIT UI bridge and initial Lua interface.
- Added CI packaging and verified a successful VitaSDK VPK build (Title ID `CGVT00001`).
- This is a shell milestone, not the complete ChatGPT client. Authentication, API transport, streaming, persistence, localization controls and notifications remain pending.
