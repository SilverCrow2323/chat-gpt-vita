#include "siwc_listener.h"
#include "siwc_crypto.h"
#include <string.h>
#include <stdio.h>
#include <psp2/net/net.h>
#include <psp2/kernel/threadmgr.h>

#define CALLBACK_REQUEST_MAX 4096
#define CALLBACK_TARGET_MAX 3072

static void listener_set_state(siwc_listener_t *listener, int state) {
    __atomic_store_n(&listener->state, state, __ATOMIC_RELEASE);
}
static int listener_get_state(const siwc_listener_t *listener) {
    return __atomic_load_n(&listener->state, __ATOMIC_ACQUIRE);
}

static int send_all(int fd, const char *data, size_t length) {
    size_t sent = 0;
    while (sent < length) {
        int n = sceNetSend(fd, data + sent, (unsigned int)(length - sent), 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

static void reply_http(int fd, int ok) {
    const char *body_ok = "Sign-in callback received. Return to ChatGPT Vita.";
    const char *body_bad = "Invalid sign-in callback. Return to ChatGPT Vita and retry.";
    const char *body = ok ? body_ok : body_bad;
    char response[512];
    int n = snprintf(response, sizeof(response),
        "HTTP/1.1 %s\r\n"
        "Content-Type: text/plain; charset=utf-8\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n"
        "Content-Length: %u\r\n\r\n%s",
        ok ? "200 OK" : "400 Bad Request",
        (unsigned int)strlen(body), body);
    if (n > 0 && (size_t)n < sizeof(response)) send_all(fd, response, (size_t)n);
}

static int read_request(int fd, char *out, size_t cap) {
    size_t used = 0;
    if (!out || cap < 8) return -1;
    while (used + 1 < cap) {
        int n = sceNetRecv(fd, out + used, (unsigned int)(cap - used - 1), 0);
        if (n <= 0) return -1;
        used += (size_t)n;
        out[used] = '\0';
        if (strstr(out, "\r\n\r\n")) return 0;
    }
    return -1;
}

static int callback_thread(SceSize args, void *argp) {
    siwc_listener_t *listener = *(siwc_listener_t **)argp;
    char request[CALLBACK_REQUEST_MAX];
    char target[CALLBACK_TARGET_MAX];
    char callback_url[CALLBACK_TARGET_MAX + 128];
    char method[8], version[16];
    int client, parsed = -1;
    (void)args;

    client = sceNetAccept(listener->server_socket, NULL, NULL);
    if (client < 0) {
        listener_set_state(listener, -1);
        return 0;
    }
    listener->client_socket = client;
    memset(request, 0, sizeof(request));
    memset(target, 0, sizeof(target));
    if (read_request(client, request, sizeof(request)) == 0 &&
        sscanf(request, "%7s %3071s %15s", method, target, version) == 3 &&
        strcmp(method, "GET") == 0 &&
        strncmp(target, SIWC_CALLBACK_PATH "?", strlen(SIWC_CALLBACK_PATH) + 1) == 0) {
        int n = snprintf(callback_url, sizeof(callback_url),
                         "http://127.0.0.1:%u%s", (unsigned int)listener->port, target);
        if (n > 0 && (size_t)n < sizeof(callback_url))
            parsed = siwc_parse_callback(callback_url, &listener->callback);
    }
    reply_http(client, parsed == 0);
    sceNetSocketClose(client);
    listener->client_socket = -1;
    sceNetSocketClose(listener->server_socket);
    listener->server_socket = -1;
    listener_set_state(listener, parsed == 0 ? 2 : -1);
    memset(request, 0, sizeof(request));
    memset(target, 0, sizeof(target));
    memset(callback_url, 0, sizeof(callback_url));
    return 0;
}

int siwc_listener_start(siwc_listener_t *listener) {
    unsigned char random_port[2];
    SceNetSockaddrIn address;
    int fd = -1;
    if (!listener) return -1;
    memset(listener, 0, sizeof(*listener));
    listener->server_socket = -1;
    listener->client_socket = -1;
    listener->thread_id = -1;
    listener_set_state(listener, 0);
    if (siwc_random_bytes(random_port, sizeof(random_port)) != 0) return -1;
    unsigned int base = 49152U + ((((unsigned int)random_port[0] << 8) | random_port[1]) % 16384U);

    for (unsigned int i = 0; i < 32; ++i) {
        unsigned int port = 49152U + ((base - 49152U + i) % 16384U);
        fd = sceNetSocket("siwc_loopback", SCE_NET_AF_INET, SCE_NET_SOCK_STREAM, SCE_NET_IPPROTO_TCP);
        if (fd < 0) return -1;
        memset(&address, 0, sizeof(address));
        address.sin_len = sizeof(address);
        address.sin_family = SCE_NET_AF_INET;
        address.sin_port = sceNetHtons((unsigned short)port);
        address.sin_addr.s_addr = sceNetHtonl(SCE_NET_INADDR_LOOPBACK);
        if (sceNetBind(fd, (SceNetSockaddr *)&address, sizeof(address)) == 0) {
            listener->port = (unsigned short)port;
            break;
        }
        sceNetSocketClose(fd);
        fd = -1;
    }
    if (fd < 0 || sceNetListen(fd, 1) < 0) {
        if (fd >= 0) sceNetSocketClose(fd);
        return -1;
    }
    listener->server_socket = fd;
    listener_set_state(listener, 1);
    listener->thread_id = sceKernelCreateThread("siwc_callback",
        callback_thread, 0x10000100, 0x10000, 0, 0, NULL);
    if (listener->thread_id < 0 ||
        sceKernelStartThread(listener->thread_id, sizeof(listener), &listener) < 0) {
        siwc_listener_stop(listener);
        return -1;
    }
    return 0;
}

int siwc_listener_poll(const siwc_listener_t *listener, siwc_callback_t *callback) {
    if (!listener) return -1;
    if (listener_get_state(listener) == 2) {
        if (callback) memcpy(callback, &listener->callback, sizeof(*callback));
        return 1;
    }
    return listener_get_state(listener) < 0 ? -1 : 0;
}

void siwc_listener_stop(siwc_listener_t *listener) {
    if (!listener) return;
    if (listener->server_socket >= 0) {
        sceNetSocketAbort(listener->server_socket, 0);
        sceNetSocketClose(listener->server_socket);
        listener->server_socket = -1;
    }
    if (listener->client_socket >= 0) {
        sceNetSocketAbort(listener->client_socket, 0);
        sceNetSocketClose(listener->client_socket);
        listener->client_socket = -1;
    }
    if (listener->thread_id >= 0) {
        sceKernelWaitThreadEnd(listener->thread_id, NULL, NULL);
        sceKernelDeleteThread(listener->thread_id);
        listener->thread_id = -1;
    }
    if (listener_get_state(listener) == 1) listener_set_state(listener, 0);
}
