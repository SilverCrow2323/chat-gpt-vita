#include "siwc_flow.h"
#include "siwc.h"
#include "siwc_crypto.h"
#include "siwc_listener.h"
#include "siwc_token_response.h"
#include "siwc_jwt.h"
#include "siwc_storage.h"
#include "../net/http_client.h"
#include <psp2/appmgr.h>
#include <stdio.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

static siwc_listener_t g_listener = { .server_socket = -1, .client_socket = -1, .thread_id = -1 };
static siwc_flow_state_t g_state = SIWC_FLOW_IDLE;
static char g_verifier[SIWC_PKCE_LENGTH + 1];
static char g_challenge[SIWC_PKCE_LENGTH + 1];
static char g_state_token[SIWC_PKCE_LENGTH + 1];
static char g_nonce[SIWC_PKCE_LENGTH + 1];
static char g_redirect_uri[128];
static char g_issued_client_id[256];
static char g_pending_client_id[256];
static int g_first_registration = 1;
static char g_authorization_code[SIWC_MAX_VALUE];
static char g_access_token[SIWC_ACCESS_TOKEN_MAX];
static char g_refresh_token[SIWC_REFRESH_TOKEN_MAX];
static char g_session_client_id[256];
static time_t g_access_expires_at;
static char g_last_error[192];
static void set_flow_error(const char *stage, int code) {
    snprintf(g_last_error, sizeof(g_last_error), "%s (0x%08X)", stage, (unsigned int)code);
}
const char *siwc_flow_last_error(void) { return g_last_error[0] ? g_last_error : "No additional diagnostic"; }

void siwc_flow_cancel(void) {
    siwc_listener_stop(&g_listener);
    memset(g_verifier, 0, sizeof(g_verifier));
    memset(g_challenge, 0, sizeof(g_challenge));
    memset(g_state_token, 0, sizeof(g_state_token));
    memset(g_nonce, 0, sizeof(g_nonce));
    memset(g_issued_client_id, 0, sizeof(g_issued_client_id));
    memset(g_pending_client_id, 0, sizeof(g_pending_client_id));
    g_first_registration = 1;
    memset(g_authorization_code, 0, sizeof(g_authorization_code));
    memset(g_redirect_uri, 0, sizeof(g_redirect_uri));
    g_state = SIWC_FLOW_IDLE;
}

void siwc_credentials_clear(void) {
    memset(g_access_token, 0, sizeof(g_access_token));
    memset(g_refresh_token, 0, sizeof(g_refresh_token));
    memset(g_session_client_id, 0, sizeof(g_session_client_id));
    g_access_expires_at = 0;
}

int siwc_credentials_is_authenticated(void) {
    time_t now = time(NULL);
    return g_access_token[0] != '\0' && now >= 0 && now < g_access_expires_at;
}

int siwc_credentials_get_access_token(char *out, size_t out_size) {
    size_t n;
    if (!out || out_size == 0) return -1;
    out[0] = '\0';
    if (!siwc_credentials_is_authenticated() && siwc_credentials_refresh() != 0) return -1;
    n = strlen(g_access_token);
    if (n >= out_size) return -1;
    memcpy(out, g_access_token, n + 1);
    return 0;
}

int siwc_credentials_get_refresh_token(char *out, size_t out_size) {
    size_t n;
    if (!out || out_size == 0) return -1;
    out[0] = '\0';
    if (!g_refresh_token[0]) return -1;
    n = strlen(g_refresh_token);
    if (n >= out_size) return -1;
    memcpy(out, g_refresh_token, n + 1);
    return 0;
}

int siwc_flow_start(const char *host_id) {
    siwc_authorize_params_t params;
    char authorize_url[8192];
    int n, rc;
    g_last_error[0] = '\0';
    if (!host_id || !host_id[0]) { set_flow_error("Installation ID unavailable", -1); return -1; }
    if (g_state == SIWC_FLOW_WAITING) return -1;
    if (g_state != SIWC_FLOW_IDLE) siwc_flow_cancel();

    /* Initializes NetCtl -> Net -> SSL -> HTTP before opening the callback socket. */
    if (g_session_client_id[0]) {
        memcpy(g_pending_client_id, g_session_client_id, strlen(g_session_client_id) + 1);
        g_first_registration = 0;
    } else {
        int loaded = siwc_load_client_id("ux0:data/ChatGPTVita/client_id.txt", g_pending_client_id, sizeof(g_pending_client_id));
        if (loaded < 0) { set_flow_error("Cannot read issued client ID from ux0", loaded); return -1; }
        g_first_registration = loaded == 0;
    }
    rc = vita_https_init();
    if (rc != 0) { set_flow_error("Vita network/HTTPS initialization failed", rc); return -1; }
    rc = siwc_listener_start(&g_listener);
    if (rc != 0) { set_flow_error("Loopback callback listener failed", rc); return -1; }
    n = snprintf(g_redirect_uri, sizeof(g_redirect_uri),
                 "http://127.0.0.1:%u%s", (unsigned int)g_listener.port,
                 SIWC_CALLBACK_PATH);
    if (n < 0 || (size_t)n >= sizeof(g_redirect_uri) ||
        siwc_generate_pkce(g_verifier, g_challenge) != 0 ||
        siwc_generate_state_nonce(g_state_token, g_nonce) != 0) {
        set_flow_error("PKCE/state/authorization URL preparation failed", -1);
        siwc_flow_cancel();
        return -1;
    }

    memset(&params, 0, sizeof(params));
    params.client_id = g_first_registration ? "dynamic_agent_client" : g_pending_client_id;
    params.agent_name_hint = g_first_registration ? "ChatGPT Vita" : NULL;
    params.host_id = host_id;
    params.redirect_uri = g_redirect_uri;
    params.state = g_state_token;
    params.nonce = g_nonce;
    params.pkce_challenge = g_challenge;
    rc = siwc_build_authorize_url(authorize_url, sizeof(authorize_url), &params);
    if (rc != 0) {
        set_flow_error("Authorization URL is invalid or too long", rc);
        siwc_flow_cancel();
        return -1;
    }

    g_state = SIWC_FLOW_WAITING;
    rc = sceAppMgrLaunchAppByUri(0x20000, authorize_url);
    memset(authorize_url, 0, sizeof(authorize_url));
    if (rc < 0) {
        set_flow_error("Vita could not launch the system browser", rc);
        siwc_flow_cancel();
        return -1;
    }
    return 0;
}

siwc_flow_state_t siwc_flow_poll(void) {
    siwc_callback_t callback;
    char issued_client_id[256];
    int rc;
    if (g_state != SIWC_FLOW_WAITING) return g_state;
    rc = siwc_listener_poll(&g_listener, &callback);
    if (rc == 0) return SIWC_FLOW_WAITING;
    if (rc < 0) {
        set_flow_error("Loopback callback listener stopped unexpectedly", rc);
        siwc_flow_cancel();
        g_state = SIWC_FLOW_ERROR;
        return g_state;
    }
    rc = (int)siwc_validate_callback(&callback, g_state_token, g_first_registration,
                                    g_first_registration ? NULL : g_pending_client_id,
                                    issued_client_id, sizeof(issued_client_id));
    if (rc != SIWC_CALLBACK_OK) {
        set_flow_error("OAuth callback validation failed", rc);
        memset(&callback, 0, sizeof(callback));
        siwc_listener_stop(&g_listener);
        siwc_flow_cancel();
        g_state = SIWC_FLOW_ERROR;
        return g_state;
    }
    memcpy(g_authorization_code, callback.code, strlen(callback.code) + 1);
    memcpy(g_issued_client_id, issued_client_id, strlen(issued_client_id) + 1);
    memset(&callback, 0, sizeof(callback));
    memset(issued_client_id, 0, sizeof(issued_client_id));
    siwc_listener_stop(&g_listener);
    g_state = SIWC_FLOW_CODE_RECEIVED;
    return g_state;
}

int siwc_flow_take_code(char *code, size_t code_size,
                        char *verifier, size_t verifier_size,
                        char *client_id, size_t client_id_size,
                        char *redirect_uri, size_t redirect_size,
                        char *nonce, size_t nonce_size) {
    if (g_state != SIWC_FLOW_CODE_RECEIVED || !code || !verifier ||
        !client_id || !redirect_uri || !nonce ||
        strlen(g_authorization_code) >= code_size ||
        strlen(g_verifier) >= verifier_size ||
        strlen(g_issued_client_id) >= client_id_size ||
        strlen(g_redirect_uri) >= redirect_size ||
        strlen(g_nonce) >= nonce_size) return -1;
    strcpy(code, g_authorization_code);
    strcpy(verifier, g_verifier);
    strcpy(client_id, g_issued_client_id);
    strcpy(redirect_uri, g_redirect_uri);
    strcpy(nonce, g_nonce);
    memset(g_authorization_code, 0, sizeof(g_authorization_code));
    memset(g_verifier, 0, sizeof(g_verifier));
    memset(g_challenge, 0, sizeof(g_challenge));
    memset(g_state_token, 0, sizeof(g_state_token));
    memset(g_nonce, 0, sizeof(g_nonce));
    memset(g_issued_client_id, 0, sizeof(g_issued_client_id));
    memset(g_redirect_uri, 0, sizeof(g_redirect_uri));
    g_state = SIWC_FLOW_IDLE;
    return 0;
}

int siwc_flow_exchange(void) {
    char code[SIWC_MAX_VALUE], verifier[SIWC_PKCE_LENGTH + 1];
    char client_id[256], redirect_uri[128], nonce[SIWC_PKCE_LENGTH + 1];
    char form[SIWC_MAX_VALUE * 4], response[16384];
    siwc_token_response_t token;
    int form_len, http_status = 0, rc = -1;
    memset(code, 0, sizeof(code));
    memset(verifier, 0, sizeof(verifier));
    memset(client_id, 0, sizeof(client_id));
    memset(redirect_uri, 0, sizeof(redirect_uri));
    memset(nonce, 0, sizeof(nonce));
    memset(form, 0, sizeof(form));
    memset(response, 0, sizeof(response));
    memset(&token, 0, sizeof(token));

    if (siwc_flow_take_code(code, sizeof(code), verifier, sizeof(verifier),
            client_id, sizeof(client_id), redirect_uri, sizeof(redirect_uri),
            nonce, sizeof(nonce)) != 0) { set_flow_error("Authorization code missing", -1); goto cleanup; }
    form_len = siwc_build_token_form(form, sizeof(form), client_id, code, verifier, redirect_uri);
    if (form_len <= 0) { set_flow_error("Cannot build token exchange request", form_len); goto cleanup; }
    int http_rc = vita_https_post(SIWC_TOKEN_URL, "application/x-www-form-urlencoded",
            form, (size_t)form_len, response, sizeof(response), &http_status);
    if (http_rc != 0 || http_status != 200) { set_flow_error("OAuth token HTTPS exchange failed", http_rc != 0 ? http_rc : http_status); goto cleanup; }
    if (siwc_parse_token_response(response, strlen(response), &token) != 0 || !token.refresh_token[0]) { set_flow_error("OAuth token response invalid or missing refresh token", -1); goto cleanup; }
    if (siwc_validate_id_token_online(token.id_token, nonce, client_id) != 0) { set_flow_error("OpenAI ID-token/JWKS verification failed", -1); goto cleanup; }

    time_t now = time(NULL);
    if (now < 0) goto cleanup;
    siwc_credentials_clear();
    memcpy(g_access_token, token.access_token, strlen(token.access_token) + 1);
    memcpy(g_refresh_token, token.refresh_token, strlen(token.refresh_token) + 1);
    memcpy(g_session_client_id, client_id, strlen(client_id) + 1);
    siwc_store_client_id("ux0:data/ChatGPTVita/client_id.txt", client_id);
    g_access_expires_at = now + (time_t)token.expires_in;
    rc = 0;
    g_last_error[0] = '\0';

cleanup:
    siwc_clear_token_response(&token);
    memset(code, 0, sizeof(code));
    memset(verifier, 0, sizeof(verifier));
    memset(client_id, 0, sizeof(client_id));
    memset(redirect_uri, 0, sizeof(redirect_uri));
    memset(nonce, 0, sizeof(nonce));
    memset(form, 0, sizeof(form));
    memset(response, 0, sizeof(response));
    return rc;
}

int siwc_credentials_refresh(void) {
    char form[SIWC_MAX_VALUE * 4], response[16384];
    siwc_token_response_t token;
    int form_len, http_status = 0, rc = -1;
    time_t now;
    memset(form, 0, sizeof(form));
    memset(response, 0, sizeof(response));
    memset(&token, 0, sizeof(token));
    if (!g_refresh_token[0] || !g_session_client_id[0]) goto cleanup;
    form_len = siwc_build_refresh_form(form, sizeof(form), g_session_client_id, g_refresh_token);
    if (form_len <= 0) goto cleanup;
    if (vita_https_post(SIWC_TOKEN_URL, "application/x-www-form-urlencoded",
            form, (size_t)form_len, response, sizeof(response), &http_status) != 0 ||
        http_status != 200) goto cleanup;
    if (siwc_parse_token_response(response, strlen(response), &token) != 0) goto cleanup;
    if (siwc_validate_refresh_id_token_online(token.id_token, g_session_client_id) != 0) goto cleanup;
    now = time(NULL);
    if (now < 0) goto cleanup;
    memset(g_access_token, 0, sizeof(g_access_token));
    memcpy(g_access_token, token.access_token, strlen(token.access_token) + 1);
    if (token.refresh_token[0]) {
        memset(g_refresh_token, 0, sizeof(g_refresh_token));
        memcpy(g_refresh_token, token.refresh_token, strlen(token.refresh_token) + 1);
    }
    g_access_expires_at = now + (time_t)token.expires_in;
    rc = 0;
cleanup:
    siwc_clear_token_response(&token);
    memset(form, 0, sizeof(form));
    memset(response, 0, sizeof(response));
    return rc;
}
