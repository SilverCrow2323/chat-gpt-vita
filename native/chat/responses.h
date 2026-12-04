#ifndef CHATGPT_VITA_RESPONSES_H
#define CHATGPT_VITA_RESPONSES_H
#include <stddef.h>

#define CHAT_RESPONSE_TEXT_MAX 8192
#define CHAT_RESPONSE_ERROR_MAX 512

typedef int (*chat_delta_callback)(const char *delta, size_t length, void *userdata);

typedef struct {
    char text[CHAT_RESPONSE_TEXT_MAX];
    size_t text_length;
    char error[CHAT_RESPONSE_ERROR_MAX];
    int http_status;
    int completed;
} chat_response_t;

/* Sends one prompt to the OpenAI Responses API using the signed-in ChatGPT session.
 * The response text is accumulated locally while deltas are delivered to callback.
 */
int chat_send_prompt(const char *prompt, chat_response_t *response,
                     chat_delta_callback callback, void *userdata);
#endif
