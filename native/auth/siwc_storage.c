#include "siwc_storage.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

static int valid_host_id(const char *s) {
    if (!s || strlen(s) != SIWC_HOST_ID_LENGTH || strncmp(s, "urn:uuid:", 9) != 0)
        return 0;
    for (size_t i = 9; i < SIWC_HOST_ID_LENGTH; ++i) {
        size_t k = i - 9;
        if (k == 8 || k == 13 || k == 18 || k == 23) {
            if (s[i] != '-') return 0;
        } else if (!isxdigit((unsigned char)s[i])) return 0;
    }
    return s[23] == '4' &&
        (s[28] == '8' || s[28] == '9' || s[28] == 'a' || s[28] == 'b');
}

int siwc_load_or_create_host_id(const char *path, char *out, size_t out_size) {
    char tmp[1024], loaded[SIWC_HOST_ID_LENGTH + 2];
    FILE *f;
    if (!path || !out || out_size < SIWC_HOST_ID_LENGTH + 1 ||
        strlen(path) + 5 >= sizeof(tmp)) return -1;
    out[0] = '\0';
    f = fopen(path, "rb");
    if (f) {
        size_t n = fread(loaded, 1, sizeof(loaded) - 1, f);
        loaded[n] = '\0';
        int failed = ferror(f);
        fclose(f);
        if (!failed && n == SIWC_HOST_ID_LENGTH &&
            valid_host_id(loaded)) {
            memcpy(out, loaded, SIWC_HOST_ID_LENGTH);
            out[SIWC_HOST_ID_LENGTH] = '\0';
            memset(loaded, 0, sizeof(loaded));
            return 0;
        }
        memset(loaded, 0, sizeof(loaded));
    }

    if (siwc_generate_host_id(out) != 0) return -1;
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    f = fopen(tmp, "wb");
    if (!f) { memset(out, 0, out_size); return -1; }
    size_t written = fwrite(out, 1, SIWC_HOST_ID_LENGTH, f);
    int flush_error = fflush(f);
    int close_error = fclose(f);
    if (written != SIWC_HOST_ID_LENGTH || flush_error != 0 || close_error != 0 ||
        rename(tmp, path) != 0) {
        remove(tmp);
        memset(out, 0, out_size);
        return -1;
    }
    return 0;
}
