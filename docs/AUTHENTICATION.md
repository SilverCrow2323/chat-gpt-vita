# Authentication — Sign in with ChatGPT

## Chosen integration

Use OpenAI's documented **Sign in with ChatGPT for open-source clients** flow, including optional ChatGPT plan usage. Eligible open-source clients can request authorization to use the user's ChatGPT plan for supported Responses API requests. This is not a website session and does not expose existing ChatGPT conversations or Memory.

Official documentation:
- https://developers.openai.com/siwc/token-sharing-open-source
- https://developers.openai.com/siwc/token-sharing-open-source/sign-in
- https://developers.openai.com/siwc/token-sharing-open-source/token-reference
- https://developers.openai.com/siwc/token-sharing-open-source/errors-and-recovery

## Implemented protocol core

The current native module is `native/auth/siwc.c` with public declarations in `native/auth/siwc.h`.

It currently provides:
- Authorization URL construction for the documented authorization endpoint.
- First-registration handling using `dynamic_agent_client` and `agent_name_hint`.
- Returning-client support by accepting a previously issued client ID and optional same-account `id_token_hint` / `login_hint`.
- Required loopback redirect shape: `http://127.0.0.1:<port>/auth/callback`.
- Fixed identity + plan-usage scopes and Responses API resource.
- Callback query parsing, percent decoding and rejection of duplicate recognized security-sensitive parameters.
- Constant-time OAuth state comparison and exact `chatgpt.tokens.use.direct` scope detection.

Host-side tests are in `tests/test_siwc.c` and run in CI before the VitaSDK package build.

This module deliberately does not generate randomness or claim to perform cryptography. Callers must provide cryptographically secure state, nonce and PKCE challenge values. It is not yet connected to a live browser, callback listener or token endpoint.

## Required first-registration parameters

The first authorization uses:
- `client_id=dynamic_agent_client`
- `agent_name_hint=ChatGPT Vita`
- Stable per-installation `ext_agent_host_id`
- `response_type=code`
- `redirect_uri=http://127.0.0.1:<port>/auth/callback`
- `scope=openid profile email offline_access resource.invoke chatgpt.tokens.use.direct`
- `resource=https://api.openai.com/v1`
- Fresh `state`, `nonce`, `code_challenge` and `code_challenge_method=S256`

For subsequent authorization, use the saved issued `client_id`, not `dynamic_agent_client`; omit `agent_name_hint`. The issued ID belongs to the selected ChatGPT account/workspace. Keep it associated with the validated identity and never mix registrations.

## Callback and token exchange

Start the loopback listener before opening the browser. The callback must return to the exact URI used in the authorization request. For first registration, the callback must include the newly issued `client_id`; reject an incomplete registration. For a returning client, retain the pending issued client ID if the callback omits it, and reject a conflicting ID.

Validate the callback `state` before handling the authorization result. If the callback contains an OAuth error such as `access_denied`, stop the flow and do not exchange a code.

Exchange the authorization code with a form-encoded `authorization_code` grant at `https://auth.openai.com/api/accounts/oauth/token`, including the issued client ID, code, PKCE verifier, exact redirect URI and resource. No client secret is used in this open-source public-client flow.

## Validation and plan permission

Validate the ID-token signature against OpenAI's published JWKS. Verify issuer, audience against the issued client ID, expiry and nonce. Associate the validated `sub` with the issued client ID. Do not treat email or `sub` as a workspace identifier.

A valid identity token alone does not authorize inference. Check the token response's granted scopes for the exact `chatgpt.tokens.use.direct` scope. If it is absent or consent is declined, do not send a Responses API request through ChatGPT plan usage.

## Device constraints and remaining work

Not yet implemented or hardware-verified:
- Secure random generation for state, nonce, PKCE verifier and host identity.
- System browser launch and loopback listener on Vita firmware 3.65.
- HTTPS/TLS, OIDC discovery and JWKS signature verification on Vita.
- Token exchange, refresh-token rotation and revocation.
- Protected credential storage and account separation.
- End-to-end sign-in on a physical Vita 1000.

If the system browser cannot reliably return to the loopback callback, investigate only an explicitly documented supported alternative. Never scrape cookies, intercept passwords or call private ChatGPT website endpoints.

## Credential handling rules

Never log authorization codes, access tokens, refresh tokens or ID tokens. Keep secrets in native code, not Lua or UI status text. Save each account/workspace registration separately. Replace the access token, expiry, granted scopes and rotating refresh token together after a successful refresh. Retain the stable host ID for the lifetime of the Vita installation.

## Fallback policy

If eligibility, registration or plan-usage consent is unavailable, explain the reason. Do not silently substitute a personal API key, unofficial web endpoint or shared credential. An optional API-key mode is not part of the selected default.
