#include "notification.h"
#include <string.h>
#include <stdint.h>
#include <psp2/notificationutil.h>
#include <psp2/sysmodule.h>

#define NOTIFICATION_BUFFER_UNITS (0x410 / sizeof(SceWChar16))
static int g_notification_ready;

static size_t utf8_to_utf16(const char *src, SceWChar16 *dst, size_t cap) {
    size_t n = 0;
    const unsigned char *p = (const unsigned char *)(src ? src : "");
    while (*p && n + 2 < cap) {
        uint32_t cp;
        if (*p < 0x80) cp = *p++;
        else if ((*p & 0xE0) == 0xC0 && p[1]) { cp = ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) { cp = ((uint32_t)(p[0] & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) { cp = ((uint32_t)(p[0] & 7) << 18) | ((uint32_t)(p[1] & 0x3F) << 12) | ((uint32_t)(p[2] & 0x3F) << 6) | (p[3] & 0x3F); p += 4; }
        else { cp = 0xFFFD; ++p; }
        if (cp <= 0xFFFF) dst[n++] = (SceWChar16)cp;
        else { cp -= 0x10000; dst[n++] = (SceWChar16)(0xD800 | (cp >> 10)); dst[n++] = (SceWChar16)(0xDC00 | (cp & 0x3FF)); }
    }
    dst[n] = 0;
    return n;
}

int vita_notify_send(const char *utf8_text) {
    SceWChar16 message[NOTIFICATION_BUFFER_UNITS];
    int rc;
    if (!utf8_text || !utf8_text[0]) return -1;
    if (!g_notification_ready) {
        rc = sceSysmoduleLoadModule(SCE_SYSMODULE_NOTIFICATION_UTIL);
        if (rc < 0) return rc;
        g_notification_ready = 1;
    }
    memset(message, 0, sizeof(message));
    utf8_to_utf16(utf8_text, message, NOTIFICATION_BUFFER_UNITS);
    rc = sceNotificationUtilSendNotification(message);
    memset(message, 0, sizeof(message));
    return rc;
}
