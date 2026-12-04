#include "siwc_flow.h"
#include "siwc.h"
#include "siwc_crypto.h"
#include "siwc_listener.h"
#include "../net/http_client.h"
#include <psp2/appmgr.h>
#include <stdio.h>
#include <string.h>

static siwc_listener_t g_listener = { .server_socket = -1, .client_socket = -1, .thread_id = -1 };
static siwc_flow_state_t g_state = SIWC_FLOW_IDLE;
static char g_verifier[SIWC_PKCE_LENGTH + 1];
static char g_challenge[SIWC_PKCE_LENGTH + 1];
static char g_state_token[SIWC_PKCE_LENGTH + 1];
static char g_nonce[SIWC_PKCE_LENGTH + 1];
static char g_redirect_uri[128];
static char g_issued_client_id[256];
static char g_authorization_code[SIWC_MAX_VALUE];

void siwc_flow_cancel(void) {
    siwc_listener_stop(&g_listener);
    memset(g_verifier, 0, sizeof(g_verifier));
    memset(g_challenge, 0, sizeof(g_challenge));
    memset(g_state_token, 0, sizeof(g_state_token));
    memset(g_nonce, 0, sizeof(g_nonce));
    memset(g_issued_client_id, 0, sizeof(g_issued_client_id));
    memset(g_authorization_code, 0, sizeof(g_authorization_code));
    memset(g_redirect_uri, 0, sizeof(g_redirect_uri));
    g_state = SIWC_FLOW_IDLE;
}

int siwc_flow_start(const char *host_id) {
    siwc_authorize_params_t params;
    char authorize_url[8192];
    int n, rc;
    if (!host_id || !host_id[0]) return -1;
    if (g_state == SIWC_FLOW_WAITING) return -1;
    if (g_state != SIWC_FLOW_IDLE) siwc_flow_cancel();

    /* Initializes NetCtl -> Net -> SSL -> HTTP before opening the callback socket. */
    if (vita_https_init() != 0) return -1;
    if (siwc_listener_start(&g_listener) != 0) return -1;
    n = snprintf(g_redirect_uri, sizeof(g_redirect_uri),
                 "http://127.0.0.1:%u%s", (unsigned int)g_listener.port,
                 SIWC_CALLBACK_PATH);
    if (n < 0 || (size_t)n >= sizeof(g_redirect_uri) ||
        siwc_generate_pkce(g_verifier, g_challenge) != 0 ||
        siwc_generate_state_nonce(g_state_token, g_nonce) != 0) {
        siwc_flow_cancel();
        return -1;
    }

    memset(&params, 0, sizeof(params));
    params.client_id = "dynamic_agent_client";
    params.agent_name_hint = "ChatGPT Vita";
    params.host_id = host_id;
    params.redirect_uri = g_redirect_uri;
    params.state = g_state_token;
    params.nonce = g_nonce;
    params.pkce_challenge = g_challenge;
    rc = siwc_build_authorize_url(authorize_url, sizeof(authorize_url), &params);
    if (rc != 0) {
        siwc_flow_cancel();
        return -1;
    }

    g_state = SIWC_FLOW_WAITING;
    rc = sceAppMgrLaunchAppByUri(0x20000, authorize_url);
    memset(authorize_url, 0, sizeof(authorize_url));
    if (rc < 0) {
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
        siwc_flow_cancel();
        g_state = SIWC_FLOW_ERROR;
        return g_state;
    }
    rc = (int)siwc_validate_callback(&callback, g_state_token, 1, NULL,
                                    issued_client_id, sizeof(issued_client_id));
    if (rc != SIWC_CALLBACK_OK) {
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
                        char *redirect_uri, size_t redirect_size) {
    if (g_state != SIWC_FLOW_CODE_RECEIVED || !code || !verifier ||
        !client_id || !redirect_uri ||
        strlen(g_authorization_code) >= code_size ||
        strlen(g_verifier) >= verifier_size ||
        strlen(g_issued_client_id) >= client_id_size ||
        strlen(g_redirect_uri) >= redirect_size) return -1;
    strcpy(code, g_authorization_code);
    strcpy(verifier, g_verifier);
    strcpy(client_id, g_issued_client_id);
    strcpy(redirect_uri, g_redirect_uri);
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
