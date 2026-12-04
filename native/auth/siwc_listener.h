#ifndef CHATGPT_VITA_SIWC_LISTENER_H
#define CHATGPT_VITA_SIWC_LISTENER_H
#include "siwc.h"
#include <stdint.h>

typedef struct {
    int server_socket;
    int client_socket;
    int thread_id;
    volatile int state; /* 0 idle, 1 waiting, 2 callback received, -1 error */
    unsigned short port;
    siwc_callback_t callback;
} siwc_listener_t;

/* Binds only to IPv4 loopback; caller must have initialized SceNet. */
int siwc_listener_start(siwc_listener_t *listener);
const char *siwc_listener_last_error(void);
int siwc_listener_poll(const siwc_listener_t *listener, siwc_callback_t *callback);
void siwc_listener_stop(siwc_listener_t *listener);
#endif
