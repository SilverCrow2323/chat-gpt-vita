# Authentication — Sign in with ChatGPT

## Chosen integration

Use OpenAI's documented **Sign in with ChatGPT for open-source clients** flow, including optional ChatGPT plan usage. This is the intended no-personal-API-key route for an eligible local open-source client.

The user signs in with their existing ChatGPT account in the system browser. Google sign-in may be offered by OpenAI as part of its own login experience. ChatGPT plan usage is a separate permission that the user must explicitly approve.

Official documentation:
- https://developers.openai.com/siwc/quickstart
- https://developers.openai.com/siwc/token-sharing-open-source
- https://developers.openai.com/siwc/token-sharing-open-source/sign-in
- https://developers.openai.com/siwc/token-sharing-open-source/accounts-and-sessions

## Important distinction

This flow authorizes eligible Responses API requests using the user's ChatGPT plan. It does **not**:
- embed the ChatGPT website or reproduce its private web session;
- grant access to the user's existing ChatGPT conversations or memory;
- guarantee every ChatGPT feature, model or tool is available to this client;
- bypass plan limits, eligibility, workspace policy or usage controls.

ChatGPT Vita remains a native chat application with its own local conversation list and UI. The official sign-in page is used for authentication and consent.

## Open-source client flow

1. Generate and persist one stable opaque `ext_agent_host_id` for this Vita installation before first sign-in. A UUIDv4 URI (`urn:uuid:...`) is a documented supported option; a JWK thumbprint URI is preferred by the docs.
2. Start a short-lived loopback callback listener using the exact documented callback behavior.
3. Generate fresh cryptographically secure OAuth `state`, `nonce` and PKCE verifier/challenge for every attempt.
4. Launch the system browser to the official OpenAI authorization and dynamic client-registration flow.
5. The user signs in and separately consents to ChatGPT plan usage.
6. Receive the authorization code, state and newly issued client ID (on first registration) on the loopback callback.
7. Verify state, exchange the code with PKCE and the issued/saved client ID.
8. Validate ID token signature against official JWKS, exact issuer, audience, expiry, nonce and other documented claims. Validate granted scopes and plan-usage permission.
9. Store account metadata and credentials in native protected storage. Keep tokens out of Lua, logs and notification events.
10. Use the access token only for documented eligible Responses API requests. Stream until `response.completed`.

The exact authorization URL, query parameters, callback port/path, scopes, token fields, refresh behavior and error handling must be taken from the current official open-source sign-in pages and pinned in implementation notes. Do not copy the separate commercial website OAuth flow or invent endpoints.

## Client and host identity

The OAuth registration's issued `client_id` is user/workspace-bound. The Vita installation is an agent host and must keep a stable opaque host ID. Do not use email, account ID or other personal data as the host ID. Reuse the saved client ID for later sign-ins for the same account/workspace; do not dynamically register on every launch.

## Device constraints

The PS Vita needs to open the system browser and receive a loopback redirect. Before implementation is considered feasible, verify:
- whether VitaSDK can launch the system browser with the required URL;
- whether a loopback HTTP listener can bind and receive the browser redirect on the same device;
- browser-to-app handoff behavior and timeout/cancel handling;
- TLS, JWKS and token endpoint validation on firmware 3.65;
- secure token storage and refresh on-device.

If the system browser cannot reliably return to the loopback callback, investigate an explicitly documented supported redirect alternative. Never scrape browser cookies or intercept passwords.

## Fallback policy

If OpenAI eligibility, registration or plan-usage consent is unavailable, show a clear explanation and retry/help path. Do not silently substitute an API key, unofficial web endpoint, or shared credential. An optional API-key mode would require a separate explicit product decision and risk disclosure; it is not the selected default.

## Current status

The integration is selected from current official documentation but is not implemented or device-tested. No sign-in or API request may be described as working until verified on real Vita hardware.
