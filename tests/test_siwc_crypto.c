#include "../native/auth/siwc_crypto.h"
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int is_b64url(const char *s) {
    for (; *s; ++s)
        if (!(isalnum((unsigned char)*s) || *s == '-' || *s == '_')) return 0;
    return 1;
}

int main(void) {
    char verifier[SIWC_PKCE_LENGTH + 1], challenge[SIWC_PKCE_LENGTH + 1];
    char state[SIWC_PKCE_LENGTH + 1], nonce[SIWC_PKCE_LENGTH + 1];
    char host[SIWC_HOST_ID_LENGTH + 1], digest[44];
    const unsigned char abc[] = "abc";
    assert(siwc_sha256_base64url(digest, sizeof(digest), abc, 3) == 0);
    assert(strcmp(digest, "ungWv48Bz-pBQUDeXa4iI7ADYaOWF3qctBD_YfIAFa0") == 0);
    assert(siwc_generate_pkce(verifier, challenge) == 0);
    assert(strlen(verifier) == SIWC_PKCE_LENGTH && is_b64url(verifier));
    assert(strlen(challenge) == SIWC_PKCE_LENGTH && is_b64url(challenge));
    assert(strcmp(verifier, challenge) != 0);
    assert(siwc_generate_state_nonce(state, nonce) == 0);
    assert(strlen(state) == SIWC_PKCE_LENGTH && is_b64url(state));
    assert(strlen(nonce) == SIWC_PKCE_LENGTH && is_b64url(nonce));
    assert(strcmp(state, nonce) != 0);
    assert(siwc_generate_host_id(host) == 0);
    assert(strncmp(host, "urn:uuid:", 9) == 0 && strlen(host) == SIWC_HOST_ID_LENGTH);
    assert(host[17] == '4');
    assert(host[22] == '8' || host[22] == '9' || host[22] == 'a' || host[22] == 'b');
    puts("SIWC cryptographic material tests passed");
    return 0;
}
