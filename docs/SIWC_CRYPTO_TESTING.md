# SIWC Cryptographic Test Boundaries

This note describes what the host cryptographic tests establish and what they do not.

## Host-test coverage

`tests/test_siwc_crypto.c` verifies:

- Base64url encoding for one-byte and two-byte tails, without padding.
- Rejection when the output buffer cannot hold the encoded value and its terminating NUL.
- SHA-256 base64url output against fixed known-answer vectors, including the empty message.
- PKCE verifier/challenge shape and independent state/nonce generation.
- UUIDv4 version and variant bits in the installation host identifier.

The host implementation reads entropy from `/dev/urandom`; the Vita implementation uses the system RNG. Host tests therefore validate the shared encoding and protocol-material logic, not the Vita kernel RNG implementation.

## Security work still required

These tests do not establish browser-launch correctness, loopback listener security, TLS certificate validation, JWKS signature verification, token storage confidentiality, refresh/revocation, or eligibility to use a ChatGPT plan. Those remain separate release gates in `ROADMAP.md`.

Never log authorization codes or tokens. Never infer plan entitlement from an ID token alone; enforce the exact granted `chatgpt.tokens.use.direct` scope after validating the token response.

## Reproduction

Run the repository's host test workflow or build the test target with the host OpenSSL dependency. A green host run is not a substitute for testing the Vita CSPRNG and native networking path on firmware 3.65.
