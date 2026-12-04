# Authentication — Sign in with ChatGPT

## Chosen integration

Use OpenAI's documented **Sign in with ChatGPT for open-source clients** flow, including optional ChatGPT plan usage. Eligible open-source clients can request authorization for eligible Responses API requests. This is not a ChatGPT website session and does not expose existing ChatGPT conversations or Memory.

Official documentation:
- https://developers.openai.com/siwc/token-sharing-open-source
- https://developers.openai.com/siwc/token-sharing-open-source/sign-in
- https://developers.openai.com/siwc/token-sharing-open-source/profiles-and-sessions
- https://developers.openai.com/siwc/token-sharing-open-source/token-reference
- https://developers.openai.com/siwc/token-sharing-open-source/errors-and-recovery

## Implemented native flow

The current native implementation includes:
- First-registration authorization using `dynamic_agent_client` and `agent_name_hint=ChatGPT Vita`.
- Returning-client authorization using the issued `oaiapp_...` client ID, persisted as a non-secret identifier.
- Stable UUIDv4 installation host ID persisted under `ux0:data/ChatGPTVita/host_id.txt`.
- Vita CSPRNG-backed PKCE verifier/S256 challenge, fresh state and nonce.
- Loopback-only callback listener bound to `127.0.0.1`, random high port and strict callback parsing.
- System-browser launch orchestration through Vita AppMgr.
- HTTPS GET/POST transport with certificate, hostname, certificate-date and known-CA verification enabled.
- Authorization-code exchange using the exact redirect URI, PKCE verifier, issued client ID and Responses API resource.
- Token response parsing and enforcement of `chatgpt.tokens.use.direct`.
- RS256 ID-token signature verification against OpenAI's discovery document/JWKS, plus issuer, audience, expiry and nonce checks.
- Refresh-token grant support and verification of a returned rotated ID token.
- Access and refresh tokens held in native memory only; the user signs in again after closing the application.

Host-side protocol, crypto, JSON and storage tests plus the VitaSDK VPK build run in GitHub Actions.

## First registration parameters

- `client_id=dynamic_agent_client`
- `agent_name_hint=ChatGPT Vita`
- Stable per-installation `ext_agent_host_id`
- `response_type=code`
- `redirect_uri=http://127.0.0.1:<port>/auth/callback`
- Scopes: `openid profile email offline_access resource.invoke chatgpt.tokens.use.direct`
- `resource=https://api.openai.com/v1`
- Fresh `state`, `nonce`, `code_challenge` and `code_challenge_method=S256`

For subsequent authorization, use the saved issued client ID, not `dynamic_agent_client`, and omit `agent_name_hint`. The client ID is public registration metadata, not a credential.

## Validation and plan permission

Validate callback state before processing an OAuth result. Reject conflicting client IDs and malformed or duplicated security parameters. Handle OAuth errors without exchanging a code.

Validate the ID-token signature against OpenAI's published JWKS. Verify issuer, audience against the issued client ID, expiry and nonce. A valid identity token alone does not authorize inference: the granted token response must include the exact `chatgpt.tokens.use.direct` scope. If it is absent or consent is declined, do not send a Responses API request through ChatGPT plan usage.

The Responses API client sends `store:false`; conversation context and history are maintained locally by this application.

## Credential handling and limitations

- Never log authorization codes, access tokens, refresh tokens or ID tokens.
- Keep secrets in native code, not Lua or UI status text.
- Access and refresh tokens are not written to disk. Vita does not provide a desktop-style OS keychain, so this version deliberately requires a new sign-in after app exit.
- The non-secret issued client ID and stable host ID are persisted.
- Server-side token revocation is not implemented.
- Refresh behavior is implemented but has not yet been verified against a live authorized account.
- Browser suspension/resume, loopback callback delivery, TLS compatibility and the complete sign-in/chat sequence still require testing on a physical Vita 1000 running firmware 3.65 Ensō.

Do not claim physical-device compatibility until those tests pass. Do not collect ChatGPT passwords, scrape browser cookies, call private ChatGPT website endpoints, silently switch to a personal API key, or share credentials across installations.

## Fallback policy

If eligibility, registration or plan-usage consent is unavailable, explain the reason. Do not silently substitute a personal API key, unofficial web endpoint or shared credential. An optional API-key mode is not part of the selected default.
