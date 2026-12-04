#include "ime.h"
#include <string.h>
#include <stdint.h>
#include <psp2/apputil.h>
#include <psp2/common_dialog.h>
#include <psp2/ime_dialog.h>
#include <psp2/sysmodule.h>
#include <psp2/kernel/threadmgr.h>

#define INPUT_LIMIT SCE_IME_DIALOG_MAX_TEXT_LENGTH

static uint16_t title16[SCE_IME_DIALOG_MAX_TITLE_LENGTH];
static uint16_t initial16[INPUT_LIMIT + 1];
static uint16_t result16[INPUT_LIMIT + 1];
static int app_util_ready;

static size_t utf8_to_utf16(const char *src, uint16_t *dst, size_t cap) {
    size_t n = 0;
    const unsigned char *p = (const unsigned char *)(src ? src : "");
    while (*p && n + 2 < cap) {
        uint32_t cp;
        if (*p < 0x80) cp = *p++;
        else if ((*p & 0xE0) == 0xC0 && p[1]) { cp = ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) { cp = ((uint32_t)(p[0] & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) { cp = ((uint32_t)(p[0] & 7) << 18) | ((uint32_t)(p[1] & 0x3F) << 12) | ((uint32_t)(p[2] & 0x3F) << 6) | (p[3] & 0x3F); p += 4; }
        else { cp = 0xFFFD; ++p; }
        if (cp <= 0xFFFF) dst[n++] = (uint16_t)cp;
        else { cp -= 0x10000; dst[n++] = (uint16_t)(0xD800 | (cp >> 10)); dst[n++] = (uint16_t)(0xDC00 | (cp & 0x3FF)); }
    }
    dst[n] = 0;
    return n;
}

static size_t utf16_to_utf8(const uint16_t *src, char *dst, size_t cap) {
    size_t n = 0;
    for (size_t i = 0; src[i]; ++i) {
        uint32_t cp = src[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && src[i+1] >= 0xDC00 && src[i+1] <= 0xDFFF) {
            cp = 0x10000 + (((cp - 0xD800) << 10) | (src[++i] - 0xDC00));
        }
        size_t need = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
        if (n + need >= cap) break;
        if (need == 1) dst[n++] = (char)cp;
        else if (need == 2) { dst[n++] = (char)(0xC0 | (cp >> 6)); dst[n++] = (char)(0x80 | (cp & 0x3F)); }
        else if (need == 3) { dst[n++] = (char)(0xE0 | (cp >> 12)); dst[n++] = (char)(0x80 | ((cp >> 6) & 0x3F)); dst[n++] = (char)(0x80 | (cp & 0x3F)); }
        else { dst[n++] = (char)(0xF0 | (cp >> 18)); dst[n++] = (char)(0x80 | ((cp >> 12) & 0x3F)); dst[n++] = (char)(0x80 | ((cp >> 6) & 0x3F)); dst[n++] = (char)(0x80 | (cp & 0x3F)); }
    }
    dst[n] = '\0';
    return n;
}

int vita_ime_input(char *out, size_t out_size, const char *title, const char *initial) {
    SceImeDialogParam param;
    SceImeDialogResult result;
    int status, rc;
    if (!out || out_size < 2) return -1;
    out[0] = '\0';
    if (!app_util_ready) {
        SceAppUtilInitParam init;
        SceAppUtilBootParam boot;
        memset(&init, 0, sizeof(init));
        memset(&boot, 0, sizeof(boot));
        rc = sceAppUtilInit(&init, &boot);
        if (rc < 0) return -1;
        app_util_ready = 1;
    }
    rc = sceSysmoduleLoadModule(SCE_SYSMODULE_IME);
    if (rc < 0 && rc != 0x800F0013) return -1;
    memset(title16, 0, sizeof(title16));
    memset(initial16, 0, sizeof(initial16));
    memset(result16, 0, sizeof(result16));
    utf8_to_utf16(title && title[0] ? title : "ChatGPT Vita", title16, SCE_IME_DIALOG_MAX_TITLE_LENGTH);
    utf8_to_utf16(initial ? initial : "", initial16, INPUT_LIMIT + 1);
    sceImeDialogParamInit(&param);
    param.supportedLanguages = 0x0007FFFFULL;
    param.languagesForced = SCE_TRUE;
    param.type = SCE_IME_TYPE_DEFAULT;
    param.option = SCE_IME_OPTION_MULTILINE;
    param.dialogMode = SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
    param.title = title16;
    param.maxTextLength = INPUT_LIMIT;
    param.initialText = initial16;
    param.inputTextBuffer = result16;
    rc = sceImeDialogInit(&param);
    if (rc < 0) return -1;
    do {
        sceKernelDelayThread(50000);
        status = sceImeDialogGetStatus();
    } while (status == SCE_COMMON_DIALOG_STATUS_RUNNING);
    memset(&result, 0, sizeof(result));
    rc = sceImeDialogGetResult(&result);
    sceImeDialogTerm();
    if (rc < 0 || result.button != SCE_IME_DIALOG_BUTTON_CLOSE) return 1;
    utf16_to_utf8(result16, out, out_size);
    return 0;
}
