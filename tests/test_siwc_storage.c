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
    const char *client_path = "siwc_test_client_id.tmp";
    char client_id[256];
    remove(client_path);
    assert(siwc_load_client_id(client_path, client_id, sizeof(client_id)) == 0);
    assert(siwc_store_client_id(client_path, "oaiapp_test_123") == 0);
    assert(siwc_load_client_id(client_path, client_id, sizeof(client_id)) == 1);
    assert(strcmp(client_id, "oaiapp_test_123") == 0);
    assert(siwc_store_client_id(client_path, "not-an-oaiapp-id") != 0);
    remove(client_path);
    puts("SIWC persistent host identity and client ID tests passed");
    return 0;
}
