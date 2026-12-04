#include "../native/auth/siwc_token_response.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char valid[] =
        "{\"access_token\":\"access-secret\",\"refresh_token\":\"refresh-secret\","
        "\"id_token\":\"header.payload.signature\",\"token_type\":\"Bearer\","
        "\"scope\":\"openid profile chatgpt.tokens.use.direct\",\"expires_in\":3600}";
    const char no_scope[] =
        "{\"access_token\":\"a\",\"refresh_token\":\"r\",\"id_token\":\"i\","
        "\"token_type\":\"Bearer\",\"scope\":\"openid profile\",\"expires_in\":3600}";
    siwc_token_response_t token;
    assert(siwc_parse_token_response(valid, strlen(valid), &token) == 0);
    assert(strcmp(token.access_token, "access-secret") == 0);
    assert(strcmp(token.refresh_token, "refresh-secret") == 0);
    assert(strcmp(token.id_token, "header.payload.signature") == 0);
    assert(token.expires_in == 3600);
    assert(siwc_parse_token_response(no_scope, strlen(no_scope), &token) != 0);
    assert(token.access_token[0] == '\0' && token.id_token[0] == '\0');
    puts("SIWC token response tests passed");
    return 0;
}
