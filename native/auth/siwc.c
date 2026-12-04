#include "siwc.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static int append_char(char *out, size_t cap, size_t *used, char c) {
    if (*used + 1 >= cap) return -1;
    out[(*used)++] = c;
    out[*used] = '\0';
    return 0;
}

static int url_encode(char *out, size_t cap, const char *in) {
    static const char hex[] = "0123456789ABCDEF";
    size_t used = 0;
    if (!out || !cap || !in) return -1;
    out[0] = '\0';
    for (const unsigned char *p = (const unsigned char *)in; *p; ++p) {
        unsigned char c = *p;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            if (append_char(out, cap, &used, (char)c)) return -1;
        } else {
            if (used + 3 >= cap) return -1;
            out[used++] = '%';
            out[used++] = hex[c >> 4];
            out[used++] = hex[c & 15];
            out[used] = '\0';
        }
    }
    return 0;
}

static int valid_loopback_redirect(const char *uri) {
    const char *prefix = "http://127.0.0.1:";
    const char *port;
    unsigned long n = 0;
    if (!uri || strncmp(uri, prefix, strlen(prefix)) != 0) return 0;
    port = uri + strlen(prefix);
    if (!isdigit((unsigned char)*port)) return 0;
    while (isdigit((unsigned char)*port)) {
        n = n * 10 + (unsigned long)(*port - '0');
        if (n > 65535) return 0;
        ++port;
    }
    if (n == 0 || strcmp(port, SIWC_CALLBACK_PATH) != 0) return 0;
    return 1;
}

#define ADD_PARAM(key, value) do { \
    if ((value) && (value)[0]) { \
        if (url_encode(encoded, sizeof(encoded), (value)) != 0) return -1; \
        int n = snprintf(out + used, out_size - used, "%s%s=%s", first ? "?" : "&", (key), encoded); \
        if (n < 0 || (size_t)n >= out_size - used) return -1; \
        used += (size_t)n; first = 0; \
    } \
} while (0)

int siwc_build_authorize_url(char *out, size_t out_size,
                             const siwc_authorize_params_t *p) {
    char encoded[SIWC_MAX_VALUE * 3];
    size_t used;
    int first = 1;
    if (!out || !out_size || !p || !p->client_id || !p->host_id ||
        !p->redirect_uri || !p->state || !p->nonce || !p->pkce_challenge)
        return -1;
    if (!valid_loopback_redirect(p->redirect_uri)) return -1;
    if (strcmp(p->client_id, "dynamic_agent_client") == 0 &&
        (!p->agent_name_hint || !p->agent_name_hint[0])) return -1;

    used = (size_t)snprintf(out, out_size, "%s", SIWC_AUTH_URL);
    if (used >= out_size) return -1;
    ADD_PARAM("client_id", p->client_id);
    ADD_PARAM("response_type", "code");
    ADD_PARAM("redirect_uri", p->redirect_uri);
    ADD_PARAM("scope", SIWC_SCOPES);
    ADD_PARAM("resource", SIWC_RESOURCE);
    ADD_PARAM("state", p->state);
    ADD_PARAM("nonce", p->nonce);
    ADD_PARAM("code_challenge_method", "S256");
    ADD_PARAM("code_challenge", p->pkce_challenge);
    ADD_PARAM("ext_agent_host_id", p->host_id);
    if (strcmp(p->client_id, "dynamic_agent_client") == 0)
        ADD_PARAM("agent_name_hint", p->agent_name_hint);
    ADD_PARAM("id_token_hint", p->id_token_hint);
    ADD_PARAM("login_hint", p->login_hint);
    return 0;
}
#undef ADD_PARAM

static int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int decode_component(char *out, size_t cap, const char *src, size_t len) {
    size_t j = 0;
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = (unsigned char)src[i];
        if (c == '+') c = ' ';
        else if (c == '%') {
            if (i + 2 >= len) return -1;
            int hi = hex_value(src[i + 1]), lo = hex_value(src[i + 2]);
            if (hi < 0 || lo < 0) return -1;
            c = (unsigned char)((hi << 4) | lo);
            i += 2;
        }
        if (c == '\0' || j + 1 >= cap) return -1;
        out[j++] = (char)c;
    }
    out[j] = '\0';
    return 0;
}

static int assign_param(siwc_callback_t *out, const char *key,
                        const char *value) {
    char *dst = NULL;
    size_t cap = 0;
#define MATCH(name, field) if (strcmp(key, name) == 0) { dst = out->field; cap = sizeof(out->field); }
    MATCH("code", code)
    else MATCH("state", state)
    else MATCH("client_id", client_id)
    else MATCH("scope", scope)
    else MATCH("error", error)
    else MATCH("error_description", error_description)
#undef MATCH
    if (!dst) return 0; /* Ignore unrelated OAuth response fields. */
    if (dst[0] != '\0') return -1; /* Reject duplicate security-sensitive keys. */
    if (strlen(value) >= cap) return -1;
    memcpy(dst, value, strlen(value) + 1);
    return 0;
}

int siwc_parse_callback(const char *callback, siwc_callback_t *out) {
    const char *q, *end;
    if (!callback || !out) return -1;
    memset(out, 0, sizeof(*out));
    q = strchr(callback, '?');
    if (!q) {
        if (callback[0] != '?') return -1;
        q = callback;
    }
    ++q;
    end = strchr(q, '#');
    if (!end) end = q + strlen(q);
    while (q < end) {
        const char *amp = memchr(q, '&', (size_t)(end - q));
        const char *pair_end = amp ? amp : end;
        const char *eq = memchr(q, '=', (size_t)(pair_end - q));
        char key[128], value[SIWC_MAX_VALUE];
        size_t key_len = eq ? (size_t)(eq - q) : (size_t)(pair_end - q);
        size_t value_len = eq ? (size_t)(pair_end - eq - 1) : 0;
        if (!key_len || key_len >= sizeof(key) ||
            decode_component(key, sizeof(key), q, key_len) != 0 ||
            decode_component(value, sizeof(value), eq ? eq + 1 : pair_end, value_len) != 0 ||
            assign_param(out, key, value) != 0) return -1;
        q = amp ? amp + 1 : end;
    }
    return out->state[0] ? 0 : -1;
}

int siwc_validate_state(const char *expected, const char *received) {
    size_t a, b;
    unsigned char diff = 0;
    if (!expected || !received) return 0;
    a = strlen(expected); b = strlen(received);
    if (a != b || a == 0) return 0;
    for (size_t i = 0; i < a; ++i)
        diff |= (unsigned char)expected[i] ^ (unsigned char)received[i];
    return diff == 0;
}

int siwc_has_plan_usage_scope(const char *scope_list) {
    const char *needle = "chatgpt.tokens.use.direct";
    size_t n = strlen(needle);
    if (!scope_list) return 0;
    const char *p = scope_list;
    while (*p) {
        while (*p == ' ' || *p == '\t') ++p;
        const char *start = p;
        while (*p && *p != ' ' && *p != '\t') ++p;
        if ((size_t)(p - start) == n && memcmp(start, needle, n) == 0) return 1;
    }
    return 0;
}


siwc_callback_result_t siwc_validate_callback(
    const siwc_callback_t *cb, const char *expected_state,
    int first_registration, const char *pending_client_id,
    char *issued_client_id, size_t issued_client_id_size) {
    const char *selected = NULL;
    if (!cb || !expected_state || !issued_client_id || issued_client_id_size == 0)
        return SIWC_CALLBACK_INVALID;
    issued_client_id[0] = '\0';
    if (!siwc_validate_state(expected_state, cb->state))
        return SIWC_CALLBACK_INVALID;
    if (cb->error[0]) return SIWC_CALLBACK_OAUTH_ERROR;
    if (!cb->code[0]) return SIWC_CALLBACK_INVALID;
    if (first_registration) {
        if (!cb->client_id[0] || strncmp(cb->client_id, "oaiapp_", 7) != 0)
            return SIWC_CALLBACK_INVALID;
        selected = cb->client_id;
    } else {
        if (!pending_client_id || !pending_client_id[0]) return SIWC_CALLBACK_INVALID;
        if (cb->client_id[0] && strcmp(cb->client_id, pending_client_id) != 0)
            return SIWC_CALLBACK_INVALID;
        selected = pending_client_id;
    }
    if (strlen(selected) >= issued_client_id_size) return SIWC_CALLBACK_INVALID;
    memcpy(issued_client_id, selected, strlen(selected) + 1);
    return SIWC_CALLBACK_OK;
}

int siwc_build_token_form(char *out, size_t out_size,
                          const char *client_id, const char *code,
                          const char *code_verifier, const char *redirect_uri) {
    char enc_client[SIWC_MAX_VALUE * 3], enc_code[SIWC_MAX_VALUE * 3];
    char enc_verifier[SIWC_MAX_VALUE * 3], enc_redirect[SIWC_MAX_VALUE * 3];
    int n;
    if (!out || !out_size || !client_id || !code || !code_verifier || !redirect_uri)
        return -1;
    if (!client_id[0] || !code[0] || !code_verifier[0] || !valid_loopback_redirect(redirect_uri))
        return -1;
    if (url_encode(enc_client, sizeof(enc_client), client_id) ||
        url_encode(enc_code, sizeof(enc_code), code) ||
        url_encode(enc_verifier, sizeof(enc_verifier), code_verifier) ||
        url_encode(enc_redirect, sizeof(enc_redirect), redirect_uri))
        return -1;
    n = snprintf(out, out_size,
        "grant_type=authorization_code&client_id=%s&code=%s&code_verifier=%s&redirect_uri=%s&resource=%s",
        enc_client, enc_code, enc_verifier, enc_redirect, SIWC_RESOURCE);
    if (n < 0 || (size_t)n >= out_size) { out[0] = '\0'; return -1; }
    return n;
}

int siwc_build_refresh_form(char *out, size_t out_size,
                            const char *client_id, const char *refresh_token) {
    char enc_client[SIWC_MAX_VALUE * 3], enc_refresh[SIWC_MAX_VALUE * 3];
    int n;
    if (!out || !out_size || !client_id || !refresh_token ||
        !client_id[0] || !refresh_token[0]) return -1;
    if (url_encode(enc_client, sizeof(enc_client), client_id) ||
        url_encode(enc_refresh, sizeof(enc_refresh), refresh_token)) return -1;
    n = snprintf(out, out_size,
        "grant_type=refresh_token&client_id=%s&refresh_token=%s&resource=%s",
        enc_client, enc_refresh, SIWC_RESOURCE);
    if (n < 0 || (size_t)n >= out_size) { out[0] = '\0'; return -1; }
    return n;
}
