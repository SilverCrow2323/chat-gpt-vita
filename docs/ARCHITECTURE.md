# Architecture

## Runtime model

One native VitaSDK process owns the application lifecycle, input and rendering. An embedded LuaJIT 2.1 VM implements screens, navigation, localization and presentation. Native C modules expose a narrow, versioned bridge for system services.

```
Vita OS / VitaSDK
  └── ChatGPT Vita native executable
      ├── UI host (libvita2d / input / lifecycle)
      ├── Embedded LuaJIT 2.1 VM
      │   ├── screens/
      │   ├── components/
      │   ├── services/
      │   └── localization/
      ├── Native bridge (versioned API)
      ├── Network worker (libcurl + Mbed TLS candidate)
      ├── OpenAI API adapter
      ├── Local storage
      └── Notification adapter
```

## Responsibilities

### Lua

- Screen composition and navigation.
- Focus and controller-driven interaction.
- Conversation presentation and scroll state.
- Localization and theme preferences.
- Loading, error and completion UI.

Lua does not own raw credentials, TLS policy, or low-level socket lifecycles.

### Native C

- Vita lifecycle, input, rendering host and filesystem integration.
- HTTPS transport, TLS validation, bounded timeouts and cancellation.
- API request serialization and response parsing.
- Credential access only through the approved credential design.
- Conversation persistence primitives.
- Native notifications.
- Stable Lua bridge and error translation.

## Threading

The UI thread must never wait synchronously for DNS, TLS, HTTP or streaming. Network work runs in a native worker with bounded queues and cancellation. Worker threads do not call Lua or mutate UI state. They publish immutable events; the main thread drains events and updates Lua state.

## Bridge contract

The bridge will be versioned and documented before screens depend on it. Functions return explicit status codes and structured values; no C pointer is retained by Lua beyond a documented lifetime. All strings crossing the boundary are UTF-8 with explicit lengths. Secrets are never returned to Lua.

## Storage

Local conversation records and preferences are distinct from any OpenAI-hosted ChatGPT history. Store data under the application data directory. Use atomic write/rename patterns, schema versioning and corruption recovery. Never log credentials, authorization headers, full prompts or response bodies by default.

## Failure behavior

Every asynchronous operation has a terminal state: success, API error, transport error, TLS error, timeout, cancellation or malformed response. UI loading indicators must always resolve. Retries are bounded and must not silently duplicate a non-idempotent request.
