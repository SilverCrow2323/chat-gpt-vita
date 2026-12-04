#include "siwc_jwt.h"
#include "siwc_crypto.h"
#include "../json/json_token.h"
#include "../net/http_client.h"
#include <mbedtls/pk.h>
#include <mbedtls/rsa.h>
#include <mbedtls/bignum.h>
#include <mbedtls/sha256.h>
#include <string.h>
#include <time.h>

#define JWT_PART_MAX 8192
#define OIDC_JSON_MAX 16384
#define JWT_TOKEN_CAP 512
#define OIDC_ISSUER "https://auth.openai.com"
#define OIDC_DISCOVERY_URL "https://auth.openai.com/.well-known/openid-configuration"
#define OIDC_JWKS_URL "https://auth.openai.com/.well-known/jwks.json"

static int copy_json_string(const char *json, const json_token_t *tokens, int count,
                            int object, const char *key, char *out, size_t cap) {
    int index = json_object_get(json, tokens, count, object, key);
    if (index < 0 || tokens[index].type != JSON_TOKEN_STRING) return -1;
    return json_token_copy_string(json, &tokens[index], out, cap) < 0 ? -1 : 0;
}

static int aud_matches(const char *json, const json_token_t *tokens, int count,
                       int claims, const char *client_id, int *aud_count) {
    int aud = json_object_get(json, tokens, count, claims, "aud");
    *aud_count = 0;
    if (aud < 0) return 0;
    if (tokens[aud].type == JSON_TOKEN_STRING) {
        char value[256];
        if (json_token_copy_string(json, &tokens[aud], value, sizeof(value)) < 0) return 0;
        *aud_count = 1;
        return strcmp(value, client_id) == 0;
    }
    if (tokens[aud].type == JSON_TOKEN_ARRAY) {
        int found = 0;
        for (int i = 0; ; ++i) {
            int item = json_array_get(tokens, count, aud, i);
            if (item < 0) break;
            if (tokens[item].type != JSON_TOKEN_STRING) return 0;
            char value[256];
            if (json_token_copy_string(json, &tokens[item], value, sizeof(value)) < 0) return 0;
            ++*aud_count;
            if (strcmp(value, client_id) == 0) found = 1;
        }
        return found;
    }
    return 0;
}

static int find_rsa_jwk(const char *jwks, const json_token_t *tokens, int count,
                        const char *kid, unsigned char *modulus, size_t modulus_cap,
                        size_t *modulus_len, unsigned char *exponent, size_t exponent_cap,
                        size_t *exponent_len) {
    int keys = json_object_get(jwks, tokens, count, 0, "keys");
    int matches = 0;
    if (keys < 0 || tokens[keys].type != JSON_TOKEN_ARRAY) return -1;
    for (int i = 0; ; ++i) {
        int key = json_array_get(tokens, count, keys, i);
        char key_kid[256], kty[16], alg[16], use[16], n[1024], e[32];
        int alg_i, use_i;
        if (key < 0) break;
        if (tokens[key].type != JSON_TOKEN_OBJECT) continue;
        if (copy_json_string(jwks, tokens, count, key, "kid", key_kid, sizeof(key_kid)) != 0 ||
            strcmp(key_kid, kid) != 0) continue;
        if (copy_json_string(jwks, tokens, count, key, "kty", kty, sizeof(kty)) != 0 ||
            strcmp(kty, "RSA") != 0) continue;
        alg_i = json_object_get(jwks, tokens, count, key, "alg");
        if (alg_i >= 0) {
            if (tokens[alg_i].type != JSON_TOKEN_STRING ||
                json_token_copy_string(jwks, &tokens[alg_i], alg, sizeof(alg)) < 0 ||
                strcmp(alg, "RS256") != 0) continue;
        }
        use_i = json_object_get(jwks, tokens, count, key, "use");
        if (use_i >= 0) {
            if (tokens[use_i].type != JSON_TOKEN_STRING ||
                json_token_copy_string(jwks, &tokens[use_i], use, sizeof(use)) < 0 ||
                strcmp(use, "sig") != 0) continue;
        }
        if (copy_json_string(jwks, tokens, count, key, "n", n, sizeof(n)) != 0 ||
            copy_json_string(jwks, tokens, count, key, "e", e, sizeof(e)) != 0) continue;
        if (++matches != 1) return -1;
        if (siwc_base64url_decode(modulus, modulus_cap, modulus_len, n, strlen(n)) != 0 ||
            siwc_base64url_decode(exponent, exponent_cap, exponent_len, e, strlen(e)) != 0)
            return -1;
    }
    if (matches != 1 || *modulus_len < 256 || *modulus_len > 512 ||
        *exponent_len == 0 || *exponent_len > 4) return -1;
    return 0;
}

int siwc_validate_id_token_documents(const char *jwt, const char *expected_nonce,
                                     const char *client_id,
                                     const char *discovery_json, size_t discovery_length,
                                     const char *jwks_json, size_t jwks_length) {
    char header_json[JWT_PART_MAX], claims_json[JWT_PART_MAX];
    char alg[16], kid[256], issuer[128], nonce[256], subject[512];
    char jwks_uri[512], azp[256];
    unsigned char signature[512], modulus[512], exponent[8], digest[32];
    size_t sig_len = 0, n_len = 0, e_len = 0;
    json_token_t header_tokens[64], claims_tokens[JWT_TOKEN_CAP];
    json_token_t discovery_tokens[128], jwks_tokens[JWT_TOKEN_CAP];
    int header_count, claims_count, discovery_count, jwks_count;
    int64_t exp = 0;
    int aud_count = 0;
    const char *dot1, *dot2;
    size_t header_len, claims_len, sig_text_len;
    mbedtls_pk_context pk;
    mbedtls_mpi N, E;
    int pk_ready = 0, rc = -1;

    if (!jwt || !client_id || !discovery_json || !jwks_json) return -1;
    dot1 = strchr(jwt, '.');
    if (!dot1) return -1;
    dot2 = strchr(dot1 + 1, '.');
    if (!dot2 || strchr(dot2 + 1, '.')) return -1;
    header_len = (size_t)(dot1 - jwt);
    claims_len = (size_t)(dot2 - dot1 - 1);
    sig_text_len = strlen(dot2 + 1);
    if (header_len == 0 || claims_len == 0 || sig_text_len == 0 ||
        header_len >= sizeof(header_json) || claims_len >= sizeof(claims_json)) return -1;
    if (siwc_base64url_decode((unsigned char *)header_json, sizeof(header_json) - 1,
                              &header_len, jwt, (size_t)(dot1 - jwt)) != 0 ||
        siwc_base64url_decode((unsigned char *)claims_json, sizeof(claims_json) - 1,
                              &claims_len, dot1 + 1, (size_t)(dot2 - dot1 - 1)) != 0 ||
        siwc_base64url_decode(signature, sizeof(signature), &sig_len,
                              dot2 + 1, sig_text_len) != 0) goto cleanup;
    header_json[header_len] = '\0';
    claims_json[claims_len] = '\0';

    header_count = json_tokens_parse(header_json, header_len, header_tokens, 64);
    claims_count = json_tokens_parse(claims_json, claims_len, claims_tokens, JWT_TOKEN_CAP);
    discovery_count = json_tokens_parse(discovery_json, discovery_length, discovery_tokens, 128);
    jwks_count = json_tokens_parse(jwks_json, jwks_length, jwks_tokens, JWT_TOKEN_CAP);
    if (header_count < 1 || claims_count < 1 || discovery_count < 1 || jwks_count < 1 ||
        header_tokens[0].type != JSON_TOKEN_OBJECT ||
        claims_tokens[0].type != JSON_TOKEN_OBJECT ||
        discovery_tokens[0].type != JSON_TOKEN_OBJECT ||
        jwks_tokens[0].type != JSON_TOKEN_OBJECT) goto cleanup;

    if (copy_json_string(header_json, header_tokens, header_count, 0, "alg", alg, sizeof(alg)) != 0 ||
        copy_json_string(header_json, header_tokens, header_count, 0, "kid", kid, sizeof(kid)) != 0 ||
        strcmp(alg, "RS256") != 0) goto cleanup;
    if (copy_json_string(discovery_json, discovery_tokens, discovery_count, 0, "issuer", issuer, sizeof(issuer)) != 0 ||
        copy_json_string(discovery_json, discovery_tokens, discovery_count, 0, "jwks_uri", jwks_uri, sizeof(jwks_uri)) != 0 ||
        strcmp(issuer, OIDC_ISSUER) != 0 || strcmp(jwks_uri, OIDC_JWKS_URL) != 0) goto cleanup;

    if (copy_json_string(claims_json, claims_tokens, claims_count, 0, "iss", issuer, sizeof(issuer)) != 0 ||
        strcmp(issuer, OIDC_ISSUER) != 0 ||
        (expected_nonce && (copy_json_string(claims_json, claims_tokens, claims_count, 0, "nonce", nonce, sizeof(nonce)) != 0 ||
                            strcmp(nonce, expected_nonce) != 0)) ||
        copy_json_string(claims_json, claims_tokens, claims_count, 0, "sub", subject, sizeof(subject)) != 0 ||
        subject[0] == '\0' ||
        !aud_matches(claims_json, claims_tokens, claims_count, 0, client_id, &aud_count)) goto cleanup;
    int azp_index = json_object_get(claims_json, claims_tokens, claims_count, 0, "azp");
    if (azp_index >= 0) {
        if (claims_tokens[azp_index].type != JSON_TOKEN_STRING ||
            json_token_copy_string(claims_json, &claims_tokens[azp_index], azp, sizeof(azp)) < 0 ||
            strcmp(azp, client_id) != 0) goto cleanup;
    } else if (aud_count > 1) {
        goto cleanup;
    }
    int exp_index = json_object_get(claims_json, claims_tokens, claims_count, 0, "exp");
    if (exp_index < 0 || json_token_to_int64(claims_json, &claims_tokens[exp_index], &exp) != 0) goto cleanup;
    time_t now = time(NULL);
    if (now < 0 || exp <= (int64_t)now) goto cleanup;

    if (find_rsa_jwk(jwks_json, jwks_tokens, jwks_count, kid,
                     modulus, sizeof(modulus), &n_len,
                     exponent, sizeof(exponent), &e_len) != 0) goto cleanup;
    mbedtls_pk_init(&pk);
    mbedtls_mpi_init(&N);
    mbedtls_mpi_init(&E);
    pk_ready = 1;
    if (mbedtls_pk_setup(&pk, mbedtls_pk_info_from_type(MBEDTLS_PK_RSA)) != 0 ||
        mbedtls_mpi_read_binary(&N, modulus, n_len) != 0 ||
        mbedtls_mpi_read_binary(&E, exponent, e_len) != 0 ||
        mbedtls_rsa_import(mbedtls_pk_rsa(pk), &N, NULL, NULL, NULL, &E) != 0 ||
        mbedtls_rsa_complete(mbedtls_pk_rsa(pk)) != 0) goto cleanup;
    mbedtls_rsa_set_padding(mbedtls_pk_rsa(pk), MBEDTLS_RSA_PKCS_V15, MBEDTLS_MD_SHA256);
    if (mbedtls_rsa_get_len(mbedtls_pk_rsa(pk)) != sig_len) goto cleanup;
    size_t signed_len = (size_t)(dot2 - jwt);
    if (signed_len > JWT_PART_MAX * 2) goto cleanup;
    mbedtls_sha256((const unsigned char *)jwt, signed_len, digest, 0);
    if (mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, digest, sizeof(digest),
                          signature, sig_len) != 0) {
        goto cleanup;
    }
    rc = 0;

cleanup:
    if (pk_ready) {
        mbedtls_mpi_free(&N);
        mbedtls_mpi_free(&E);
        mbedtls_pk_free(&pk);
    }
    memset(header_json, 0, sizeof(header_json));
    memset(claims_json, 0, sizeof(claims_json));
    memset(signature, 0, sizeof(signature));
    memset(modulus, 0, sizeof(modulus));
    memset(exponent, 0, sizeof(exponent));
    memset(digest, 0, sizeof(digest));
    return rc;
}

int siwc_validate_id_token_online(const char *jwt, const char *expected_nonce,
                                  const char *client_id) {
    char discovery[OIDC_JSON_MAX], jwks[OIDC_JSON_MAX];
    int status = 0, rc = -1;
    if (!jwt || !client_id) return -1;
    memset(discovery, 0, sizeof(discovery));
    memset(jwks, 0, sizeof(jwks));
    if (vita_https_get(OIDC_DISCOVERY_URL, discovery, sizeof(discovery), &status) != 0 ||
        status != 200) goto cleanup;
    if (vita_https_get(OIDC_JWKS_URL, jwks, sizeof(jwks), &status) != 0 ||
        status != 200) goto cleanup;
    rc = siwc_validate_id_token_documents(jwt, expected_nonce, client_id,
        discovery, strlen(discovery), jwks, strlen(jwks));
cleanup:
    memset(discovery, 0, sizeof(discovery));
    memset(jwks, 0, sizeof(jwks));
    return rc;
}

int siwc_validate_refresh_id_token_online(const char *jwt, const char *client_id) {
    return siwc_validate_id_token_online(jwt, NULL, client_id);
}
