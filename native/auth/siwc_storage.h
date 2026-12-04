#ifndef CHATGPT_VITA_SIWC_STORAGE_H
#define CHATGPT_VITA_SIWC_STORAGE_H
#include <stddef.h>
#include "siwc_crypto.h"

/* Loads the installation host ID or creates it atomically on first launch.
 * The containing directory must already exist. */
int siwc_load_or_create_host_id(const char *path, char *out, size_t out_size);
/* Client IDs are public identifiers, not credentials. Returns 1 when loaded, 0 when absent, -1 on invalid data or I/O error. */
int siwc_load_client_id(const char *path, char *out, size_t out_size);
int siwc_store_client_id(const char *path, const char *client_id);
#endif
