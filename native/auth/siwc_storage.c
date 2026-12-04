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

static int valid_client_id(const char *s) {
    if (!s || strncmp(s, "oaiapp_", 7) != 0) return 0;
    size_t n = strlen(s);
    if (n < 8 || n > 255) return 0;
    for (size_t i = 7; i < n; ++i) {
        unsigned char ch = (unsigned char)s[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) return 0;
    }
    return 1;
}

int siwc_load_client_id(const char *path, char *out, size_t out_size) {
    char value[257];
    FILE *f;
    if (!path || !out || out_size < 8) return -1;
    out[0] = '\0';
    f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(value, 1, sizeof(value) - 1, f);
    int failed = ferror(f);
    int extra = fgetc(f);
    fclose(f);
    value[n] = '\0';
    if (failed || extra != EOF || !valid_client_id(value) || n >= out_size) {
        memset(value, 0, sizeof(value));
        return -1;
    }
    memcpy(out, value, n + 1);
    memset(value, 0, sizeof(value));
    return 1;
}

int siwc_store_client_id(const char *path, const char *client_id) {
    char tmp[1024];
    FILE *f;
    if (!path || !client_id || !valid_client_id(client_id) ||
        strlen(path) + 5 >= sizeof(tmp)) return -1;
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    f = fopen(tmp, "wb");
    if (!f) return -1;
    size_t n = strlen(client_id);
    size_t written = fwrite(client_id, 1, n, f);
    int flush_error = fflush(f);
    int close_error = fclose(f);
    if (written != n || flush_error != 0 || close_error != 0 || rename(tmp, path) != 0) {
        remove(tmp);
        return -1;
    }
    return 0;
}
