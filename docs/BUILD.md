# Build Guide

Target host: MX Linux XFCE. Target device: PS Vita 1000, firmware 3.65 Ensō.

## Current state

There is no build system or source code yet. This guide is a target workflow, not evidence that the project currently builds.

## Prerequisites

Install and configure VitaSDK using the official instructions at https://vitasdk.org/. Ensure `VITASDK` points to the SDK and `$VITASDK/bin` is on `PATH`. Required tools will include CMake, make, Git and the Vita cross compiler.

## Planned build interface

Once M1 lands, the repository will provide:
- `./tools/check-deps.sh`
- `./tools/build.sh debug`
- `./tools/build.sh release`
- deterministic output path for the VPK and checksums.

The CMake project will use the VitaSDK toolchain and packaging macros. Dependency versions and hashes must be pinned. Debug and release configurations must be separate.

## Acceptance

A release build is complete only when:
1. dependency checks pass on a clean supported environment;
2. the native executable and VPK are generated;
3. the VPK installs and launches on the target Vita;
4. the build log, toolchain version and artifact checksum are recorded.

Never publish an uncompiled tree as a release.
