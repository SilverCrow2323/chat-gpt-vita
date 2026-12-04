#include "../native/json/json_token.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char json[] = "{\"access_token\":\"abc123\",\"expires_in\":3600,\"scope\":\"openid profile\",\"nested\":{\"kid\":\"key-1\"},\"items\":[1,2]}";
    json_token_t tokens[64];
    int count = json_tokens_parse(json, strlen(json), tokens, 64);
    assert(count > 0);
    int access = json_object_get(json, tokens, count, 0, "access_token");
    char value[64];
    assert(access >= 0);
    assert(json_token_copy_string(json, &tokens[access], value, sizeof(value)) == 6);
    assert(strcmp(value, "abc123") == 0);
    int expiry = json_object_get(json, tokens, count, 0, "expires_in");
    int64_t seconds = 0;
    assert(expiry >= 0 && json_token_to_int64(json, &tokens[expiry], &seconds) == 0);
    assert(seconds == 3600);
    int nested = json_object_get(json, tokens, count, 0, "nested");
    int kid = json_object_get(json, tokens, count, nested, "kid");
    assert(kid >= 0);
    assert(json_token_copy_string(json, &tokens[kid], value, sizeof(value)) == 5);
    assert(strcmp(value, "key-1") == 0);
    int items = json_object_get(json, tokens, count, 0, "items");
    int second = json_array_get(tokens, count, items, 1);
    assert(second >= 0 && json_token_to_int64(json, &tokens[second], &seconds) == 0);
    assert(seconds == 2);

    const char escaped[] = "{\"s\":\"line\\n\\uD83D\\uDE00\"}";
    count = json_tokens_parse(escaped, strlen(escaped), tokens, 64);
    assert(count > 0);
    int s = json_object_get(escaped, tokens, count, 0, "s");
    assert(s >= 0);
    assert(json_token_copy_string(escaped, &tokens[s], value, sizeof(value)) == 5);
    assert(value[0] == 'l' && value[4] == '\n');
    assert((unsigned char)value[5] == 0xF0);
    assert(json_tokens_parse("{\"x\":1", 6, tokens, 64) < 0);
    puts("JSON token tests passed");
    return 0;
}
