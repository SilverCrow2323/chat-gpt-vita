# Build and packaging

## Requirements

- VitaSDK 2026.08 or compatible release
- CMake 3.16+
- Vita target packages: `libvita2d`, `luajit`

Install with `vdpm install libvita2d luajit`.

## Build on MX Linux

```sh
export VITASDK=/usr/local/vitasdk
export PATH="$VITASDK/bin:$PATH"
vdpm install libvita2d luajit
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Expected output: `build/ChatGPTVita.vpk`. Transfer it to the console and install it with VitaShell.

## Automated build

GitHub Actions builds in the pinned `vitasdk/vitasdk:2026.08` image and uploads `ChatGPTVita.vpk` as a workflow artifact after a successful package verification.

## First shell scope

This milestone provides a native Vita executable, vita2d rendering, a LuaJIT-driven interface, basic controller navigation, and VPK packaging. It is an application-shell milestone only: account authorization, network requests, streamed model responses, persistent chat history, localization selection, and notification integration are not implemented yet. Do not treat this shell as the final ChatGPT client.
