#include "responses.h"
#include "../auth/siwc_flow.h"
#include "../net/http_client.h"
#include "../json/json_token.h"
#include <stdio.h>
#include <string.h>

#define RESPONSES_URL "https://api.openai.com/v1/responses"
#define RESPONSES_MODEL "gpt-6.1-sol"
#define REQUEST_BODY_MAX 8192
#define SSE_LINE_MAX 16384

typedef struct {
    chat_response_t *response;
    chat_delta_callback callback;
    void *userdata;
    char line[SSE_LINE_MAX];
    size_t line_length;
    int failed;
} sse_context_t;

static int append_json_string(char *out, size_t cap, size_t *used, const char *value) {
    static const char hex[] = "0123456789abcdef";
    for (const unsigned char *p = (const unsigned char *)value; *p; ++p) {
        unsigned char ch = *p;
        if (ch == '"' || ch == '\\') {
            if (*used + 2 >= cap) return -1;
            out[(*used)++] = '\\';
            out[(*used)++] = (char)ch;
        } else if (ch == '\n' || ch == '\r' || ch == '\t' || ch < 0x20) {
            if (*used + 6 >= cap) return -1;
            out[(*used)++] = '\\';
            out[(*used)++] = 'u';
            out[(*used)++] = '0';
            out[(*used)++] = '0';
            out[(*used)++] = hex[ch >> 4];
            out[(*used)++] = hex[ch & 15];
        } else {
            if (*used + 1 >= cap) return -1;
            out[(*used)++] = (char)ch;
        }
    }
    return 0;
}

static int process_sse_data(sse_context_t *ctx, const char *data, size_t length) {
    json_token_t tokens[512];
    char type[96], delta[4096], message[CHAT_RESPONSE_ERROR_MAX];
    int count, type_index, delta_index, message_index;
    if (length == 0) return 0;
    if (length == 6 && memcmp(data, "[DONE]", 6) == 0) {
        ctx->response->completed = 1;
        return 0;
    }
    count = json_tokens_parse(data, length, tokens, 512);
    if (count < 1 || tokens[0].type != JSON_TOKEN_OBJECT) return -1;
    type_index = json_object_get(data, tokens, count, 0, "type");
    if (type_index < 0 || tokens[type_index].type != JSON_TOKEN_STRING ||
        json_token_copy_string(data, &tokens[type_index], type, sizeof(type)) < 0) return -1;

    if (strcmp(type, "response.output_text.delta") == 0) {
        delta_index = json_object_get(data, tokens, count, 0, "delta");
        if (delta_index < 0 || tokens[delta_index].type != JSON_TOKEN_STRING) return -1;
        int n = json_token_copy_string(data, &tokens[delta_index], delta, sizeof(delta));
        if (n < 0 || ctx->response->text_length + (size_t)n >= sizeof(ctx->response->text)) return -1;
        memcpy(ctx->response->text + ctx->response->text_length, delta, (size_t)n);
        ctx->response->text_length += (size_t)n;
        ctx->response->text[ctx->response->text_length] = '\0';
        if (ctx->callback && ctx->callback(delta, (size_t)n, ctx->userdata) != 0) return -1;
    } else if (strcmp(type, "response.completed") == 0) {
        ctx->response->completed = 1;
    } else if (strcmp(type, "error") == 0 || strcmp(type, "response.failed") == 0) {
        message_index = json_object_get(data, tokens, count, 0, "message");
        if (message_index >= 0 && tokens[message_index].type == JSON_TOKEN_STRING &&
            json_token_copy_string(data, &tokens[message_index], message, sizeof(message)) >= 0) {
            snprintf(ctx->response->error, sizeof(ctx->response->error), "%s", message);
        } else {
            snprintf(ctx->response->error, sizeof(ctx->response->error), "Responses API returned an error event");
        }
        ctx->failed = 1;
    }
    memset(delta, 0, sizeof(delta));
    memset(message, 0, sizeof(message));
    return ctx->failed ? -1 : 0;
}

static int process_sse_line(sse_context_t *ctx) {
    size_t start = 0, length = ctx->line_length;
    if (length && ctx->line[length - 1] == '\r') --length;
    if (length >= 5 && memcmp(ctx->line, "data:", 5) == 0) {
        start = 5;
        if (start < length && ctx->line[start] == ' ') ++start;
        return process_sse_data(ctx, ctx->line + start, length - start);
    }
    return 0;
}

static int stream_chunk(const char *chunk, size_t length, void *userdata) {
    sse_context_t *ctx = (sse_context_t *)userdata;
    for (size_t i = 0; i < length; ++i) {
        if (chunk[i] == '\n') {
            if (process_sse_line(ctx) != 0) return -1;
            ctx->line_length = 0;
            continue;
        }
        if (ctx->line_length + 1 >= sizeof(ctx->line)) return -1;
        ctx->line[ctx->line_length++] = chunk[i];
        ctx->line[ctx->line_length] = '\0';
    }
    return 0;
}

int chat_send_prompt(const char *prompt, chat_response_t *response,
                     chat_delta_callback callback, void *userdata) {
    char access_token[4096], body[REQUEST_BODY_MAX];
    size_t used = 0;
    int status = 0, rc = -1;
    sse_context_t stream;
    if (!prompt || !prompt[0] || !response) return -1;
    memset(response, 0, sizeof(*response));
    memset(access_token, 0, sizeof(access_token));
    memset(body, 0, sizeof(body));
    memset(&stream, 0, sizeof(stream));
    if (siwc_credentials_get_access_token(access_token, sizeof(access_token)) != 0) {
        snprintf(response->error, sizeof(response->error), "Sign in to ChatGPT before sending a message");
        goto cleanup;
    }
    int n = snprintf(body, sizeof(body), "{\"model\":\"%s\",\"input\":\"", RESPONSES_MODEL);
    if (n < 0 || (size_t)n >= sizeof(body)) goto cleanup;
    used = (size_t)n;
    if (append_json_string(body, sizeof(body), &used, prompt) != 0) goto cleanup;
    const char suffix[] = "\",\"stream\":true,\"store\":false,\"max_output_tokens\":1024}";
    if (used + sizeof(suffix) > sizeof(body)) goto cleanup;
    memcpy(body + used, suffix, sizeof(suffix));
    stream.response = response;
    stream.callback = callback;
    stream.userdata = userdata;
    rc = vita_https_post_stream(RESPONSES_URL, access_token, body, strlen(body),
                                stream_chunk, &stream, &status);
    if (rc == 0 && stream.line_length > 0 && process_sse_line(&stream) != 0) rc = -1;
    response->http_status = status;
    if (rc != 0 || status != 200 || !response->completed || stream.failed) {
        if (!response->error[0]) {
            if (status != 200) snprintf(response->error, sizeof(response->error), "Responses API HTTP status %d", status);
            else snprintf(response->error, sizeof(response->error), "Response stream ended before completion");
        }
        rc = -1;
    } else rc = 0;
cleanup:
    memset(access_token, 0, sizeof(access_token));
    memset(body, 0, sizeof(body));
    memset(stream.line, 0, sizeof(stream.line));
    return rc;
}
