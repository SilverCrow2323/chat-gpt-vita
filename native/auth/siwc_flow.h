#ifndef CHATGPT_VITA_SIWC_FLOW_H
#define CHATGPT_VITA_SIWC_FLOW_H
#include <stddef.h>

typedef enum {
    SIWC_FLOW_ERROR = -1,
    SIWC_FLOW_IDLE = 0,
    SIWC_FLOW_WAITING = 1,
    SIWC_FLOW_CODE_RECEIVED = 2
} siwc_flow_state_t;

/* Starts the official system-browser flow. host_id must be the stable installation UUID. */
int siwc_flow_start(const char *host_id);
const char *siwc_flow_last_error(void);
/* Polls the loopback listener; returns the current siwc_flow_state_t. */
siwc_flow_state_t siwc_flow_poll(void);
/* Copies the one-time authorization code, verifier, client ID and redirect URI.
 * The caller must immediately exchange them and clear its copies.
 */
int siwc_flow_take_code(char *code, size_t code_size,
                        char *verifier, size_t verifier_size,
                        char *client_id, size_t client_id_size,
                        char *redirect_uri, size_t redirect_size,
                        char *nonce, size_t nonce_size);
int siwc_flow_exchange(void);
int siwc_credentials_get_access_token(char *out, size_t out_size);
int siwc_credentials_get_refresh_token(char *out, size_t out_size);
int siwc_credentials_refresh(void);
int siwc_credentials_is_authenticated(void);
void siwc_credentials_clear(void);
void siwc_flow_cancel(void);
#endif
