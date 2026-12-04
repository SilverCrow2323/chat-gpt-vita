#ifndef CHATGPT_VITA_HTTP_CLIENT_H
#define CHATGPT_VITA_HTTP_CLIENT_H
#include <stddef.h>
/* HTTPS-only POST. TLS certificate, hostname and validity checks remain enabled.
 * Returns 0 on transport success, with HTTP status in http_status.
 * The response is always NUL-terminated when response_size is nonzero.
 */
int vita_https_init(void);
const char *vita_https_last_error(void);
int vita_https_get(const char *url, char *response, size_t response_size, int *http_status);
typedef int (*vita_https_stream_callback)(const char *chunk, size_t length, void *userdata);
int vita_https_post_stream(const char *url, const char *bearer_token,
                           const void *body, size_t body_size,
                           vita_https_stream_callback callback, void *userdata,
                           int *http_status);
int vita_https_post(const char *url, const char *content_type,
                    const void *body, size_t body_size,
                    char *response, size_t response_size,
                    int *http_status);
#endif
