#ifndef CHATGPT_VITA_HTTP_CLIENT_H
#define CHATGPT_VITA_HTTP_CLIENT_H
#include <stddef.h>
/* HTTPS-only POST. TLS certificate, hostname and validity checks remain enabled.
 * Returns 0 on transport success, with HTTP status in http_status.
 * The response is always NUL-terminated when response_size is nonzero.
 */
int vita_https_init(void);
int vita_https_get(const char *url, char *response, size_t response_size, int *http_status);
int vita_https_post(const char *url, const char *content_type,
                    const void *body, size_t body_size,
                    char *response, size_t response_size,
                    int *http_status);
#endif
