#include "http_client.h"
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <stdio.h>
#include <psp2/sysmodule.h>
#include <psp2/net/http.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/libssl.h>

#define HTTP_POOL_SIZE (1024U * 1024U)
#define HTTP_RESPONSE_HEADERS 8192U
#define NET_MEMORY_SIZE (4U * 1024U * 1024U)
#define SSL_POOL_SIZE (300U * 1024U)
static unsigned char g_net_memory[NET_MEMORY_SIZE];

static int g_http_ready;
static char g_http_error[160];
static int http_init_error(const char *stage, int rc) { snprintf(g_http_error, sizeof(g_http_error), "%s", stage); return rc; }
const char *vita_https_last_error(void) { return g_http_error[0] ? g_http_error : "No HTTPS initialization error"; }

static int load_module(SceSysmoduleModuleId id) {
    int rc = sceSysmoduleLoadModule(id);
    /* A module already loaded by the system is not a fatal condition. */
    if (rc == SCE_SYSMODULE_LOADED) return 0;
    return rc;
}

static int http_start(void) {
    int rc;
    if (g_http_ready) return 0;
    g_http_error[0] = 0;
    if ((rc = load_module(SCE_SYSMODULE_NET)) < 0) return http_init_error("Cannot load SceNet module", rc);
    /* Vita network control must be initialized before the network stack. */
    rc = sceNetCtlInit();
    if (rc < 0) return http_init_error("sceNetCtlInit failed", rc);
    SceNetInitParam net_param;
    net_param.memory = g_net_memory;
    net_param.size = (int)sizeof(g_net_memory);
    net_param.flags = 0;
    rc = sceNetInit(&net_param);
    if (rc < 0) return http_init_error("sceNetInit failed", rc);
    if ((rc = load_module(SCE_SYSMODULE_SSL)) < 0) return http_init_error("Cannot load SceSsl module", rc);
    rc = sceSslInit(SSL_POOL_SIZE);
    if (rc < 0 && rc != (int)SCE_SSL_ERROR_ALREADY_INITED) return http_init_error("sceSslInit failed", rc);
    if ((rc = load_module(SCE_SYSMODULE_HTTP)) < 0) return http_init_error("Cannot load SceHttp module", rc);
    if ((rc = load_module(SCE_SYSMODULE_HTTPS)) < 0) return http_init_error("Cannot load SceHttps module", rc);
    rc = sceHttpInit(HTTP_POOL_SIZE);
    if (rc < 0 && rc != (int)SCE_HTTP_ERROR_ALREADY_INITED) return http_init_error("sceHttpInit failed", rc);
    /* Never weaken certificate, hostname or validity checks. */
    rc = sceHttpsEnableOption(SCE_HTTPS_FLAG_SERVER_VERIFY |
                              SCE_HTTPS_FLAG_CN_CHECK |
                              SCE_HTTPS_FLAG_NOT_AFTER_CHECK |
                              SCE_HTTPS_FLAG_NOT_BEFORE_CHECK |
                              SCE_HTTPS_FLAG_KNOWN_CA_CHECK);
    if (rc < 0) return http_init_error("Strict TLS certificate verification setup failed", rc);
    g_http_ready = 1;
    return 0;
}

int vita_https_init(void) { return http_start(); }

static int https_request(int method, const char *url, const char *content_type,
                         const void *body, size_t body_size,
                         char *response, size_t response_size,
                         int *http_status) {
    int tmpl = -1, conn = -1, req = -1, rc = -1;
    size_t used = 0;
    if (response && response_size) response[0] = '\0';
    if (http_status) *http_status = 0;
    if (!url || strncmp(url, "https://", 8) != 0 ||
        (method == SCE_HTTP_METHOD_POST && (!content_type || !body || body_size == 0)) ||
        (method == SCE_HTTP_METHOD_GET && (body != NULL || body_size != 0)) ||
        body_size > UINT_MAX || !response || response_size < 2 || !http_status)
        return -1;
    if (http_start() < 0) return -1;

    tmpl = sceHttpCreateTemplate("ChatGPT-Vita/0.1", SCE_HTTP_VERSION_1_1, 1);
    if (tmpl < 0) goto cleanup;
    if (sceHttpSetAutoRedirect(tmpl, SCE_HTTP_DISABLE) < 0) goto cleanup;
    if (sceHttpSetResolveTimeOut(tmpl, 10U * 1000U * 1000U) < 0) goto cleanup;
    if (sceHttpSetResolveRetry(tmpl, 2) < 0) goto cleanup;
    if (sceHttpSetConnectTimeOut(tmpl, 25U * 1000U * 1000U) < 0) goto cleanup;
    if (sceHttpSetSendTimeOut(tmpl, 30U * 1000U * 1000U) < 0) goto cleanup;
    if (sceHttpSetRecvTimeOut(tmpl, 45U * 1000U * 1000U) < 0) goto cleanup;

    conn = sceHttpCreateConnectionWithURL(tmpl, url, 0);
    if (conn < 0) goto cleanup;
    req = sceHttpCreateRequestWithURL(conn, method, url,
                                      (unsigned long long)body_size);
    if (req < 0) goto cleanup;
    if (sceHttpSetResponseHeaderMaxSize(req, HTTP_RESPONSE_HEADERS) < 0) goto cleanup;
    if (content_type && sceHttpAddRequestHeader(req, "Content-Type", content_type, SCE_HTTP_HEADER_OVERWRITE) < 0) goto cleanup;
    if (sceHttpAddRequestHeader(req, "Accept", "application/json", SCE_HTTP_HEADER_OVERWRITE) < 0) goto cleanup;
    if (sceHttpAddRequestHeader(req, "Cache-Control", "no-store", SCE_HTTP_HEADER_OVERWRITE) < 0) goto cleanup;
    if (sceHttpSendRequest(req, body, (unsigned int)body_size) < 0) goto cleanup;
    if (sceHttpGetStatusCode(req, http_status) < 0) goto cleanup;

    for (;;) {
        int n;
        if (used + 1 >= response_size) { rc = -2; goto cleanup; }
        n = sceHttpReadData(req, response + used, (unsigned int)(response_size - used - 1));
        if (n < 0) goto cleanup;
        if (n == 0) break;
        used += (size_t)n;
        response[used] = '\0';
    }
    rc = 0;

cleanup:
    if (req >= 0) sceHttpDeleteRequest(req);
    if (conn >= 0) sceHttpDeleteConnection(conn);
    if (tmpl >= 0) sceHttpDeleteTemplate(tmpl);
    if (rc != 0 && response && response_size) {
        memset(response, 0, response_size);
    }
    return rc;
}

int vita_https_get(const char *url, char *response, size_t response_size, int *http_status) {
    return https_request(SCE_HTTP_METHOD_GET, url, NULL, NULL, 0,
                         response, response_size, http_status);
}

int vita_https_post(const char *url, const char *content_type,
                    const void *body, size_t body_size,
                    char *response, size_t response_size,
                    int *http_status) {
    return https_request(SCE_HTTP_METHOD_POST, url, content_type, body, body_size,
                         response, response_size, http_status);
}

int vita_https_post_stream(const char *url, const char *bearer_token,
                           const void *body, size_t body_size,
                           vita_https_stream_callback callback, void *userdata,
                           int *http_status) {
    int tmpl = -1, conn = -1, req = -1, rc = -1;
    char authorization[4200];
    unsigned char chunk[4096];
    int auth_len;
    if (http_status) *http_status = 0;
    memset(authorization, 0, sizeof(authorization));
    memset(chunk, 0, sizeof(chunk));
    if (!url || strncmp(url, "https://", 8) != 0 ||
        !bearer_token || !bearer_token[0] || !body || body_size == 0 ||
        body_size > UINT_MAX || !callback || !http_status) return -1;
    auth_len = snprintf(authorization, sizeof(authorization), "Bearer %s", bearer_token);
    if (auth_len < 0 || (size_t)auth_len >= sizeof(authorization)) goto cleanup;
    if (http_start() < 0) goto cleanup;

    tmpl = sceHttpCreateTemplate("ChatGPT-Vita/0.1", SCE_HTTP_VERSION_1_1, 1);
    if (tmpl < 0) goto cleanup;
    if (sceHttpSetAutoRedirect(tmpl, SCE_HTTP_DISABLE) < 0 ||
        sceHttpSetResolveTimeOut(tmpl, 10U * 1000U * 1000U) < 0 ||
        sceHttpSetResolveRetry(tmpl, 2) < 0 ||
        sceHttpSetConnectTimeOut(tmpl, 25U * 1000U * 1000U) < 0 ||
        sceHttpSetSendTimeOut(tmpl, 30U * 1000U * 1000U) < 0 ||
        sceHttpSetRecvTimeOut(tmpl, 90U * 1000U * 1000U) < 0) goto cleanup;
    conn = sceHttpCreateConnectionWithURL(tmpl, url, 0);
    if (conn < 0) goto cleanup;
    req = sceHttpCreateRequestWithURL(conn, SCE_HTTP_METHOD_POST, url,
                                      (unsigned long long)body_size);
    if (req < 0) goto cleanup;
    if (sceHttpSetResponseHeaderMaxSize(req, HTTP_RESPONSE_HEADERS) < 0 ||
        sceHttpAddRequestHeader(req, "Content-Type", "application/json", SCE_HTTP_HEADER_OVERWRITE) < 0 ||
        sceHttpAddRequestHeader(req, "Accept", "text/event-stream", SCE_HTTP_HEADER_OVERWRITE) < 0 ||
        sceHttpAddRequestHeader(req, "Authorization", authorization, SCE_HTTP_HEADER_OVERWRITE) < 0 ||
        sceHttpAddRequestHeader(req, "Cache-Control", "no-store", SCE_HTTP_HEADER_OVERWRITE) < 0) goto cleanup;
    if (sceHttpSendRequest(req, body, (unsigned int)body_size) < 0) goto cleanup;
    if (sceHttpGetStatusCode(req, http_status) < 0) goto cleanup;
    if (*http_status != 200) { rc = 0; goto cleanup; }

    for (;;) {
        int n = sceHttpReadData(req, chunk, sizeof(chunk));
        if (n < 0) goto cleanup;
        if (n == 0) break;
        if (callback((const char *)chunk, (size_t)n, userdata) != 0) {
            rc = -2;
            goto cleanup;
        }
    }
    rc = 0;
cleanup:
    if (req >= 0) sceHttpDeleteRequest(req);
    if (conn >= 0) sceHttpDeleteConnection(conn);
    if (tmpl >= 0) sceHttpDeleteTemplate(tmpl);
    memset(authorization, 0, sizeof(authorization));
    memset(chunk, 0, sizeof(chunk));
    return rc;
}
