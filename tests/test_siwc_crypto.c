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
    char host[SIWC_HOST_ID_LENGTH + 1], digest[44], encoded[8];
    const unsigned char abc[] = "abc";
    const unsigned char one[] = {'f'};
    const unsigned char two[] = {'f', 'o'};

    /* RFC 4648 base64url tail handling: no padding, exact output length. */
    assert(siwc_base64url_encode(encoded, sizeof(encoded), one, sizeof(one)) == 2);
    assert(strcmp(encoded, "Zg") == 0);
    assert(siwc_base64url_encode(encoded, sizeof(encoded), two, sizeof(two)) == 3);
    assert(strcmp(encoded, "Zm8") == 0);
    assert(siwc_base64url_encode(encoded, 3, two, sizeof(two)) == -1);

    assert(siwc_sha256_base64url(digest, sizeof(digest), abc, 3) == 0);
    assert(strcmp(digest, "ungWv48Bz-pBQUDeXa4iI7ADYaOWF3qctBD_YfIAFa0") == 0);
    assert(siwc_sha256_base64url(digest, sizeof(digest), abc, 0) == 0);
    assert(strcmp(digest, "47DEQpj8HBSa-_TImW-5JCeuQeRkm5NMpJWZG3hSuFU") == 0);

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
    assert(host[23] == '4');
    assert(host[28] == '8' || host[28] == '9' || host[28] == 'a' || host[28] == 'b');
    puts("SIWC cryptographic material tests passed");
    return 0;
}
