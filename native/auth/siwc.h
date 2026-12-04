#ifndef CHATGPT_VITA_SIWC_H
#define CHATGPT_VITA_SIWC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SIWC_AUTH_URL "https://auth.openai.com/api/accounts/authorize"
#define SIWC_TOKEN_URL "https://auth.openai.com/api/accounts/oauth/token"
#define SIWC_RESOURCE  "https://api.openai.com/v1"
#define SIWC_SCOPES    "openid profile email offline_access resource.invoke chatgpt.tokens.use.direct"
#define SIWC_CALLBACK_PATH "/auth/callback"
#define SIWC_MAX_VALUE 2048

typedef struct {
    const char *client_id;       /* dynamic_agent_client only for first registration */
    const char *agent_name_hint; /* required only for first registration */
    const char *host_id;         /* stable ext_agent_host_id */
    const char *redirect_uri;    /* exact URI used by the listener and token exchange */
    const char *state;           /* cryptographically random, per attempt */
    const char *nonce;           /* cryptographically random, per attempt */
    const char *pkce_challenge;  /* BASE64URL(SHA256(verifier)), no padding */
    const char *id_token_hint;   /* optional, only for a previously validated account */
    const char *login_hint;      /* optional, only for the same selected account */
} siwc_authorize_params_t;

typedef struct {
    char code[SIWC_MAX_VALUE];
    char state[SIWC_MAX_VALUE];
    char client_id[SIWC_MAX_VALUE];
    char scope[SIWC_MAX_VALUE];
    char error[256];
    char error_description[SIWC_MAX_VALUE];
} siwc_callback_t;

/* Returns 0 on success; output is always NUL-terminated on success. */
int siwc_build_authorize_url(char *out, size_t out_size,
                             const siwc_authorize_params_t *params);

/* Parses the query from a full callback URL or a query string beginning with '?'. */
int siwc_parse_callback(const char *callback, siwc_callback_t *out);

/* Validate state using a constant-time comparison. */
int siwc_validate_state(const char *expected, const char *received);

/* Returns 1 only when the granted scope list contains the exact required scope. */
int siwc_has_plan_usage_scope(const char *scope_list);

#ifdef __cplusplus
}
#endif
#endif
