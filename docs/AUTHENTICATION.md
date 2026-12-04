# Authentication — Sign in with ChatGPT

## Chosen integration

Use OpenAI's documented **Sign in with ChatGPT for open-source clients** flow, including optional ChatGPT plan usage. Eligible open-source clients can request authorization to use the user's ChatGPT plan for eligible Responses API requests. This is not a website session and does not expose existing ChatGPT conversations or Memory.

Official documentation:
- https://developers.openai.com/siwc/token-sharing-open-source
- https://developers.openai.com/siwc/token-sharing-open-source/sign-in
- https://developers.openai.com/siwc/token-sharing-open-source/profiles-and-sessions
- https://developers.openai.com/siwc/token-sharing-open-source/token-reference
- https://developers.openai.com/siwc/token-sharing-open-source/errors-and-recovery

## Implemented native protocol core

Files:
- `native/auth/siwc.c`, `native/auth/siwc.h`
- `native/auth/siwc_crypto.c`, `native/auth/siwc_crypto.h`
- `tests/test_siwc.c`, `tests/test_siwc_crypto.c`

Implemented and host-tested:
- Authorization URL construction using the official endpoints, scopes and Responses API resource.
- First-registration request with `dynamic_agent_client` and consistent `agent_name_hint`.
- Returning-client request support using a previously issued client ID.
- Vita secure random generation via `sceKernelGetRandomNumber`; host test implementation reads the OS CSPRNG.
- PKCE verifier and S256 challenge generation, fresh state and nonce generation.
- UUIDv4 `urn:uuid:` host-ID generation.
- Strict loopback callback query parsing, percent decoding and duplicate recognized-parameter rejection.
- Callback state validation, OAuth error handling and binding to the pending client registration.
- Form-encoded authorization-code token exchange body with exact redirect URI and resource.
- Exact granted-scope detection for `chatgpt.tokens.use.direct`.

GitHub Actions runs the host-side protocol and crypto tests before building the Vita VPK.

## Important limits

The cryptographic primitives and OAuth message construction are implemented; the end-to-end sign-in is **not** complete. In particular:
- The generated host ID is not yet persisted across launches.
- No loopback HTTP listener or system-browser handoff is connected.
- No live token request is sent yet.
- ID-token signature/JWKS, issuer, audience, expiry and nonce validation are not implemented.
- No token refresh/revocation or protected credential profile store is implemented.
- No complete OAuth flow has been tested on physical Vita 1000 / firmware 3.65 hardware.

Do not expose a generated host ID as stable until it is stored and reused. Do not store OAuth tokens in plaintext or claim protected storage exists. Vita storage has no desktop-style OS keychain; a defensible at-rest credential design must be selected and threat-modelled before saving refresh tokens.

## Required first-registration parameters

The first authorization uses:
- `client_id=dynamic_agent_client`
- `agent_name_hint=ChatGPT Vita`
- Stable per-installation `ext_agent_host_id`
- `response_type=code`
- `redirect_uri=http://127.0.0.1:<port>/auth/callback`
- Identity scopes: `openid profile email`
- ChatGPT plan usage scopes: `offline_access resource.invoke chatgpt.tokens.use.direct`
- `resource=https://api.openai.com/v1`
- Fresh `state`, `nonce`, `code_challenge` and `code_challenge_method=S256`

For subsequent authorization, use the saved issued `client_id`, not `dynamic_agent_client`; omit `agent_name_hint`. The issued ID belongs to the selected ChatGPT account/workspace. Reuse the same host ID for the same installation. A UUIDv4 URI is supported; OpenAI also recommends a JWK-thumbprint URI when a suitable key pair exists.

## Callback and token exchange

Start the loopback listener before opening the browser. The callback must return to the exact URI used in the authorization request. For first registration, require the newly issued `oaiapp_...` client ID in the callback and save it with the pending profile. For a returning client, retain the exact pending issued client ID if the callback omits it, and reject a conflicting ID.

Validate the callback `state` before handling the authorization result. If the callback contains an OAuth error such as `access_denied`, stop the flow and do not exchange a code.

Exchange the authorization code with a form-encoded `authorization_code` grant at `https://auth.openai.com/api/accounts/oauth/token`, including the issued client ID, code, PKCE verifier, exact redirect URI and resource. No client secret is used in this open-source public-client flow.

## Validation and plan permission

Validate the ID-token signature against OpenAI's published JWKS. Verify issuer, audience against the issued client ID, expiry and nonce. Associate the validated `sub` with the issued client ID. Do not treat email or `sub` as a workspace identifier.

A valid identity token alone does not authorize inference. Check the token response's granted scopes for the exact `chatgpt.tokens.use.direct` scope. If it is absent or consent is declined, do not send a Responses API request through ChatGPT plan usage.

## Credential handling rules

Never log authorization codes, access tokens, refresh tokens or ID tokens. Keep secrets in native code, not Lua or UI status text. Save each account/workspace registration separately. Replace the access token, expiry, granted scopes and rotating refresh token together after a successful refresh. Retain the ID token only for the documented returning-account hint and verify every newly returned ID token before replacing credentials.

## Fallback policy

If eligibility, registration or plan-usage consent is unavailable, explain the reason. Do not silently substitute a personal API key, unofficial web endpoint or shared credential. An optional API-key mode is not part of the selected default.
