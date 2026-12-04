/*
 * The Vita runtime does not provide POSIX dlopen/dlsym. LuaJIT's optional
 * FFI/package.loadlib paths reference these symbols even though this app
 * embeds all of its Lua code and never loads native Lua modules at runtime.
 * These fail-closed stubs keep the embedded scripting runtime usable while
 * making dynamic native-module loading explicitly unavailable.
 */
#include <stddef.h>

void *dlopen(const char *filename, int flags) {
    (void)filename;
    (void)flags;
    return NULL;
}
void *dlsym(void *handle, const char *symbol) {
    (void)handle;
    (void)symbol;
    return NULL;
}
int dlclose(void *handle) {
    (void)handle;
    return -1;
}
char *dlerror(void) {
    return "Dynamic native modules are not supported on this Vita build";
}
