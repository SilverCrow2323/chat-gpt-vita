# Networking

## Requirements

- Direct Vita Wi-Fi connectivity.
- HTTPS only.
- Certificate chain and hostname verification enabled.
- Explicit connect/read/overall timeouts.
- DNS, TLS, HTTP, rate-limit and server errors mapped to user-facing messages.
- Network work isolated from the UI thread.
- Bounded retry policy and cancellation.
- Streaming parser must tolerate chunk boundaries and incomplete events.

## Transport decision

VitaSDK provides HTTP, sockets, network-control and SSL APIs. Candidate implementation paths are native Vita HTTP/SSL or a pinned Vita-compatible libcurl + Mbed TLS stack. Select only after a reproducible build and device test.

TLS peer verification must never be disabled to work around certificate problems. Certificate bundle provenance and update strategy must be documented. Do not require an optional system plugin merely to hide an insecure transport configuration.

## API protocol

Use documented OpenAI API endpoints and schemas only. Keep the API adapter isolated so model/request changes do not leak into UI code. The exact endpoint and streaming event parser must follow current official API documentation at implementation time.

## Test matrix

- Wi-Fi disconnected.
- DNS failure.
- Invalid/expired certificate.
- Hostname mismatch.
- Slow connection and timeout.
- HTTP 401/403, 429 and 5xx.
- Wi-Fi lost mid-stream.
- Malformed JSON and truncated stream.
- User cancellation.
