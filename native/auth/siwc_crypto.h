#ifndef CHATGPT_VITA_SIWC_CRYPTO_H
#define CHATGPT_VITA_SIWC_CRYPTO_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SIWC_PKCE_LENGTH 43
#define SIWC_HOST_ID_LENGTH 45

/* Uses the Vita system RNG on-device and the OS CSPRNG in host tests. */
int siwc_random_bytes(unsigned char *out, size_t length);
int siwc_base64url_encode(char *out, size_t out_size,
                          const unsigned char *input, size_t input_size);
int siwc_base64url_decode(unsigned char *out, size_t out_size, size_t *written,
                          const char *input, size_t input_size);
int siwc_sha256_base64url(char *out, size_t out_size,
                          const unsigned char *input, size_t input_size);
int siwc_generate_pkce(char verifier[SIWC_PKCE_LENGTH + 1],
                       char challenge[SIWC_PKCE_LENGTH + 1]);
int siwc_generate_state_nonce(char state[SIWC_PKCE_LENGTH + 1],
                              char nonce[SIWC_PKCE_LENGTH + 1]);
/* UUIDv4 host ID, formatted as urn:uuid:<uuid>. Persist and reuse per installation. */
int siwc_generate_host_id(char out[SIWC_HOST_ID_LENGTH + 1]);

#ifdef __cplusplus
}
#endif
#endif
