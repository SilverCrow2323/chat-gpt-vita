#ifndef CHATGPT_VITA_SIWC_JWT_H
#define CHATGPT_VITA_SIWC_JWT_H
#include <stddef.h>

/* Verifies RS256 against a validated OpenID discovery document and JWKS,
 * then checks issuer, audience, expiry, subject and nonce.
 */
int siwc_validate_id_token_documents(const char *jwt, const char *expected_nonce,
                                     const char *client_id,
                                     const char *discovery_json, size_t discovery_length,
                                     const char *jwks_json, size_t jwks_length);
/* Fetches official discovery/JWKS documents over the strict-TLS Vita transport. */
int siwc_validate_id_token_online(const char *jwt, const char *expected_nonce,
                                  const char *client_id);
int siwc_validate_refresh_id_token_online(const char *jwt, const char *client_id);
#endif
