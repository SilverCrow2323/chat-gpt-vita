#ifndef CHATGPT_VITA_IME_H
#define CHATGPT_VITA_IME_H
#include <stddef.h>
/* Opens the native Vita software keyboard. Returns 0 on submit, 1 on cancel, -1 on error. */
int vita_ime_input(char *out, size_t out_size, const char *title, const char *initial);
#endif
