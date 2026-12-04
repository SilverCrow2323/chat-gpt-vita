#include "../native/auth/siwc_storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char *path = "siwc_test_host_id.tmp";
    char first[SIWC_HOST_ID_LENGTH + 1], second[SIWC_HOST_ID_LENGTH + 1];
    remove(path);
    assert(siwc_load_or_create_host_id(path, first, sizeof(first)) == 0);
    assert(strlen(first) == SIWC_HOST_ID_LENGTH);
    assert(siwc_load_or_create_host_id(path, second, sizeof(second)) == 0);
    assert(strcmp(first, second) == 0);
    remove(path);
    puts("SIWC persistent host identity tests passed");
    return 0;
}
