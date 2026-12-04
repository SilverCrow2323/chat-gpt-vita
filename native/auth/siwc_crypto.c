#include "siwc_crypto.h"
#include <stdio.h>
#include <string.h>

#ifdef __vita__
#include <psp2/kernel/rng.h>
#include <mbedtls/sha256.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <openssl/sha.h>
#endif

int siwc_random_bytes(unsigned char *out, size_t length) {
    if (!out || length == 0) return -1;
#ifdef __vita__
    while (length) {
        size_t chunk = length > 64 ? 64 : length;
        if (sceKernelGetRandomNumber(out, (unsigned int)chunk) < 0) {
            memset(out, 0, length);
            return -1;
        }
        out += chunk;
        length -= chunk;
    }
    return 0;
#else
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd < 0) return -1;
    size_t done = 0;
    while (done < length) {
        ssize_t n = read(fd, out + done, length - done);
        if (n <= 0) { close(fd); memset(out, 0, length); return -1; }
        done += (size_t)n;
    }
    close(fd);
    return 0;
#endif
}

int siwc_base64url_encode(char *out, size_t out_size,
                          const unsigned char *in, size_t len) {
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    size_t required = (len / 3) * 4 + (len % 3 ? len % 3 + 1 : 0);
    size_t i = 0, j = 0;
    if (!out || !in || out_size <= required) return -1;
    while (i + 3 <= len) {
        unsigned int v = ((unsigned int)in[i] << 16) |
                         ((unsigned int)in[i + 1] << 8) | in[i + 2];
        out[j++] = alphabet[(v >> 18) & 63];
        out[j++] = alphabet[(v >> 12) & 63];
        out[j++] = alphabet[(v >> 6) & 63];
        out[j++] = alphabet[v & 63];
        i += 3;
    }
    if (len - i == 1) {
        unsigned int v = (unsigned int)in[i] << 16;
        out[j++] = alphabet[(v >> 18) & 63];
        out[j++] = alphabet[(v >> 12) & 63];
    } else if (len - i == 2) {
        unsigned int v = ((unsigned int)in[i] << 16) |
                         ((unsigned int)in[i + 1] << 8);
        out[j++] = alphabet[(v >> 18) & 63];
        out[j++] = alphabet[(v >> 12) & 63];
        out[j++] = alphabet[(v >> 6) & 63];
    }
    out[j] = '\0';
    return (int)j;
}


static int base64url_value(unsigned char ch) {
    if (ch >= 'A' && ch <= 'Z') return ch - 'A';
    if (ch >= 'a' && ch <= 'z') return ch - 'a' + 26;
    if (ch >= '0' && ch <= '9') return ch - '0' + 52;
    if (ch == '-') return 62;
    if (ch == '_') return 63;
    return -1;
}

int siwc_base64url_decode(unsigned char *out, size_t out_size, size_t *written,
                          const char *input, size_t input_size) {
    size_t i = 0, j = 0;
    if (written) *written = 0;
    if (!out || !input || !written || input_size % 4 == 1) return -1;
    size_t required = (input_size / 4) * 3 +
                      (input_size % 4 == 0 ? 0 : input_size % 4 - 1);
    if (required > out_size) return -1;
    while (i + 4 <= input_size) {
        int a = base64url_value((unsigned char)input[i]);
        int b = base64url_value((unsigned char)input[i+1]);
        int c = base64url_value((unsigned char)input[i+2]);
        int d = base64url_value((unsigned char)input[i+3]);
        if (a < 0 || b < 0 || c < 0 || d < 0) goto fail;
        unsigned int v = ((unsigned int)a << 18) | ((unsigned int)b << 12) |
                         ((unsigned int)c << 6) | (unsigned int)d;
        out[j++] = (unsigned char)(v >> 16);
        out[j++] = (unsigned char)(v >> 8);
        out[j++] = (unsigned char)v;
        i += 4;
    }
    if (input_size - i == 2) {
        int a = base64url_value((unsigned char)input[i]);
        int b = base64url_value((unsigned char)input[i+1]);
        if (a < 0 || b < 0 || (b & 15) != 0) goto fail;
        out[j++] = (unsigned char)((a << 2) | (b >> 4));
    } else if (input_size - i == 3) {
        int a = base64url_value((unsigned char)input[i]);
        int b = base64url_value((unsigned char)input[i+1]);
        int c = base64url_value((unsigned char)input[i+2]);
        if (a < 0 || b < 0 || c < 0 || (c & 3) != 0) goto fail;
        out[j++] = (unsigned char)((a << 2) | (b >> 4));
        out[j++] = (unsigned char)((b << 4) | (c >> 2));
    }
    *written = j;
    return 0;
fail:
    memset(out, 0, out_size);
    *written = 0;
    return -1;
}

int siwc_sha256_base64url(char *out, size_t out_size,
                          const unsigned char *input, size_t input_size) {
    unsigned char digest[32];
    int rc;
    if (!out || !input) return -1;
#ifdef __vita__
    rc = mbedtls_sha256(input, input_size, digest, 0);
#else
    rc = SHA256(input, input_size, digest) ? 0 : -1;
#endif
    if (rc != 0) { memset(digest, 0, sizeof(digest)); return -1; }
    rc = siwc_base64url_encode(out, out_size, digest, sizeof(digest));
    memset(digest, 0, sizeof(digest));
    return rc < 0 ? -1 : 0;
}

static int random_token(char out[SIWC_PKCE_LENGTH + 1]) {
    unsigned char raw[32];
    int rc;
    if (siwc_random_bytes(raw, sizeof(raw)) != 0) return -1;
    rc = siwc_base64url_encode(out, SIWC_PKCE_LENGTH + 1, raw, sizeof(raw));
    memset(raw, 0, sizeof(raw));
    return rc == SIWC_PKCE_LENGTH ? 0 : -1;
}

int siwc_generate_pkce(char verifier[SIWC_PKCE_LENGTH + 1],
                       char challenge[SIWC_PKCE_LENGTH + 1]) {
    if (!verifier || !challenge) return -1;
    verifier[0] = challenge[0] = '\0';
    if (random_token(verifier) != 0 ||
        siwc_sha256_base64url(challenge, SIWC_PKCE_LENGTH + 1,
                              (const unsigned char *)verifier, strlen(verifier)) != 0) {
        memset(verifier, 0, SIWC_PKCE_LENGTH + 1);
        memset(challenge, 0, SIWC_PKCE_LENGTH + 1);
        return -1;
    }
    return 0;
}

int siwc_generate_state_nonce(char state[SIWC_PKCE_LENGTH + 1],
                              char nonce[SIWC_PKCE_LENGTH + 1]) {
    if (!state || !nonce) return -1;
    state[0] = nonce[0] = '\0';
    if (random_token(state) != 0 || random_token(nonce) != 0) {
        memset(state, 0, SIWC_PKCE_LENGTH + 1);
        memset(nonce, 0, SIWC_PKCE_LENGTH + 1);
        return -1;
    }
    return 0;
}

int siwc_generate_host_id(char out[SIWC_HOST_ID_LENGTH + 1]) {
    unsigned char b[16];
    static const char hex[] = "0123456789abcdef";
    char uuid[37];
    size_t j = 0;
    if (!out || siwc_random_bytes(b, sizeof(b)) != 0) return -1;
    b[6] = (unsigned char)((b[6] & 0x0f) | 0x40);
    b[8] = (unsigned char)((b[8] & 0x3f) | 0x80);
    for (size_t i = 0; i < sizeof(b); ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) uuid[j++] = '-';
        uuid[j++] = hex[b[i] >> 4];
        uuid[j++] = hex[b[i] & 15];
    }
    uuid[j] = '\0';
    if (snprintf(out, SIWC_HOST_ID_LENGTH + 1, "urn:uuid:%s", uuid) != SIWC_HOST_ID_LENGTH) {
        memset(out, 0, SIWC_HOST_ID_LENGTH + 1);
        return -1;
    }
    memset(b, 0, sizeof(b));
    memset(uuid, 0, sizeof(uuid));
    return 0;
}
