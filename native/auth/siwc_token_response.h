#ifndef CHATGPT_VITA_SIWC_TOKEN_RESPONSE_H
#define CHATGPT_VITA_SIWC_TOKEN_RESPONSE_H
#include <stddef.h>
#include <stdint.h>

#define SIWC_ACCESS_TOKEN_MAX 4096
#define SIWC_REFRESH_TOKEN_MAX 4096
#define SIWC_ID_TOKEN_MAX 8192
#define SIWC_GRANTED_SCOPE_MAX 1024

typedef struct {
    char access_token[SIWC_ACCESS_TOKEN_MAX];
    char refresh_token[SIWC_REFRESH_TOKEN_MAX];
    char id_token[SIWC_ID_TOKEN_MAX];
    char token_type[16];
    char scope[SIWC_GRANTED_SCOPE_MAX];
    uint64_t expires_in;
} siwc_token_response_t;

/* Parses a successful OAuth token JSON response and requires Bearer, refresh,
 * ID and access tokens plus the exact plan-usage scope. Does not authenticate
 * the ID token; JWT/JWKS validation must happen before using any token.
 */
int siwc_parse_token_response(const char *json, size_t length, siwc_token_response_t *out);
void siwc_clear_token_response(siwc_token_response_t *response);
#endif
