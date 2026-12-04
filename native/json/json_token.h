#ifndef CHATGPT_VITA_JSON_TOKEN_H
#define CHATGPT_VITA_JSON_TOKEN_H
#include <stddef.h>
#include <stdint.h>

typedef enum {
    JSON_TOKEN_OBJECT = 1,
    JSON_TOKEN_ARRAY,
    JSON_TOKEN_STRING,
    JSON_TOKEN_PRIMITIVE
} json_token_type_t;

typedef struct {
    int start;
    int end;
    int parent;
    int size;
    json_token_type_t type;
} json_token_t;

int json_tokens_parse(const char *json, size_t length, json_token_t *tokens, size_t capacity);
int json_object_get(const char *json, const json_token_t *tokens, int count, int object_index, const char *key);
int json_array_get(const json_token_t *tokens, int count, int array_index, int element_index);
int json_token_copy_string(const char *json, const json_token_t *token, char *out, size_t out_size);
int json_token_to_int64(const char *json, const json_token_t *token, int64_t *value);
#endif
