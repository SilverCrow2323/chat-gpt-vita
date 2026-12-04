#include "siwc_token_response.h"
#include "siwc.h"
#include "../json/json_token.h"
#include <string.h>
#include <strings.h>

static int copy_field(const char *json, const json_token_t *tokens, int count,
                      int root, const char *name, char *out, size_t cap) {
    int index = json_object_get(json, tokens, count, root, name);
    if (index < 0 || tokens[index].type != JSON_TOKEN_STRING) return -1;
    return json_token_copy_string(json, &tokens[index], out, cap) < 0 ? -1 : 0;
}

void siwc_clear_token_response(siwc_token_response_t *response) {
    if (response) memset(response, 0, sizeof(*response));
}

int siwc_parse_token_response(const char *json, size_t length, siwc_token_response_t *out) {
    json_token_t tokens[256];
    int count, root = 0, expires;
    int64_t seconds = 0;
    if (!json || !out || length == 0) return -1;
    memset(out, 0, sizeof(*out));
    count = json_tokens_parse(json, length, tokens, sizeof(tokens) / sizeof(tokens[0]));
    if (count < 1 || tokens[root].type != JSON_TOKEN_OBJECT) goto fail;
    if (copy_field(json, tokens, count, root, "access_token",
                   out->access_token, sizeof(out->access_token)) != 0 ||
        copy_field(json, tokens, count, root, "id_token",
                   out->id_token, sizeof(out->id_token)) != 0 ||
        copy_field(json, tokens, count, root, "token_type",
                   out->token_type, sizeof(out->token_type)) != 0 ||
        copy_field(json, tokens, count, root, "scope",
                   out->scope, sizeof(out->scope)) != 0) goto fail;
    int refresh_index = json_object_get(json, tokens, count, root, "refresh_token");
    if (refresh_index >= 0) {
        if (tokens[refresh_index].type != JSON_TOKEN_STRING ||
            json_token_copy_string(json, &tokens[refresh_index], out->refresh_token,
                                   sizeof(out->refresh_token)) < 0) goto fail;
    }
    if (strcasecmp(out->token_type, "Bearer") != 0 ||
        !siwc_has_plan_usage_scope(out->scope)) goto fail;
    expires = json_object_get(json, tokens, count, root, "expires_in");
    if (expires < 0 || json_token_to_int64(json, &tokens[expires], &seconds) != 0 ||
        seconds <= 0 || seconds > 86400) goto fail;
    out->expires_in = (uint64_t)seconds;
    return 0;
fail:
    siwc_clear_token_response(out);
    return -1;
}
