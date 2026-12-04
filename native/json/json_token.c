#include "json_token.h"
#include <string.h>
#include <stdlib.h>
#include <limits.h>

static int add_token(json_token_t *t, size_t cap, int *count, int parent,
                     json_token_type_t type, int start) {
    if ((size_t)*count >= cap) return -1;
    t[*count].start = start;
    t[*count].end = -1;
    t[*count].parent = parent;
    t[*count].size = 0;
    t[*count].type = type;
    if (parent >= 0) t[parent].size++;
    return (*count)++;
}

int json_tokens_parse(const char *json, size_t length, json_token_t *tokens, size_t capacity) {
    int stack[128], depth = 0, count = 0, roots = 0;
    size_t i = 0;
    if (!json || !tokens || capacity == 0 || length > INT_MAX) return -1;
    while (i < length) {
        unsigned char ch = (unsigned char)json[i];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == ':' || ch == ',') { ++i; continue; }
        if (ch == '{' || ch == '[') {
            int parent = depth ? stack[depth - 1] : -1;
            if (!depth) roots++;
            int idx = add_token(tokens, capacity, &count, parent,
                                ch == '{' ? JSON_TOKEN_OBJECT : JSON_TOKEN_ARRAY, (int)i);
            if (idx < 0 || depth >= (int)(sizeof(stack) / sizeof(stack[0]))) return -1;
            stack[depth++] = idx;
            ++i;
            continue;
        }
        if (ch == '}' || ch == ']') {
            if (depth == 0) return -1;
            int idx = stack[depth - 1];
            if ((ch == '}' && tokens[idx].type != JSON_TOKEN_OBJECT) ||
                (ch == ']' && tokens[idx].type != JSON_TOKEN_ARRAY)) return -1;
            tokens[idx].end = (int)i + 1;
            --depth;
            ++i;
            continue;
        }
        int parent = depth ? stack[depth - 1] : -1;
        if (ch == '"') {
            if (!depth) roots++;
            size_t start = ++i;
            int closed = 0;
            while (i < length) {
                if (json[i] == '\\') {
                    i += 2;
                    if (i > length) return -1;
                    continue;
                }
                if (json[i] == '"') { closed = 1; break; }
                if ((unsigned char)json[i] < 0x20) return -1;
                ++i;
            }
            if (!closed) return -1;
            int idx = add_token(tokens, capacity, &count, parent, JSON_TOKEN_STRING, (int)start);
            if (idx < 0) return -1;
            tokens[idx].end = (int)i;
            ++i;
            continue;
        }
        if (!depth) roots++;
        size_t start = i;
        while (i < length && json[i] != ',' && json[i] != ']' && json[i] != '}' &&
               json[i] != ' ' && json[i] != '\t' && json[i] != '\r' && json[i] != '\n') ++i;
        if (i == start) return -1;
        int idx = add_token(tokens, capacity, &count, parent, JSON_TOKEN_PRIMITIVE, (int)start);
        if (idx < 0) return -1;
        tokens[idx].end = (int)i;
    }
    if (depth != 0 || roots != 1 || count == 0) return -1;
    return count;
}

static int subtree_next(const json_token_t *tokens, int count, int index) {
    int end = tokens[index].end;
    int i = index + 1;
    while (i < count && tokens[i].start < end) ++i;
    return i;
}

int json_object_get(const char *json, const json_token_t *tokens, int count,
                    int object_index, const char *key) {
    (void)json;
    if (!tokens || !key || object_index < 0 || object_index >= count ||
        tokens[object_index].type != JSON_TOKEN_OBJECT) return -1;
    int i = object_index + 1;
    while (i < count && tokens[i].start < tokens[object_index].end) {
        if (tokens[i].parent != object_index) { ++i; continue; }
        int key_index = i;
        int value_index = key_index + 1;
        if (value_index >= count || tokens[value_index].parent != object_index) return -1;
        if (tokens[key_index].type == JSON_TOKEN_STRING) {
            size_t key_len = (size_t)(tokens[key_index].end - tokens[key_index].start);
            if (strlen(key) == key_len && memcmp(json + tokens[key_index].start, key, key_len) == 0)
                return value_index;
        }
        i = subtree_next(tokens, count, value_index);
    }
    return -1;
}

int json_array_get(const json_token_t *tokens, int count, int array_index, int element_index) {
    if (!tokens || array_index < 0 || array_index >= count || element_index < 0 ||
        tokens[array_index].type != JSON_TOKEN_ARRAY) return -1;
    int i = array_index + 1, n = 0;
    while (i < count && tokens[i].start < tokens[array_index].end) {
        if (tokens[i].parent == array_index) {
            if (n == element_index) return i;
            ++n;
        }
        i = subtree_next(tokens, count, i);
    }
    return -1;
}

static int put_utf8(char *out, size_t cap, size_t *used, uint32_t cp) {
    size_t n = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
    if (*used + n >= cap) return -1;
    if (n == 1) out[(*used)++] = (char)cp;
    else if (n == 2) { out[(*used)++] = (char)(0xC0 | (cp >> 6)); out[(*used)++] = (char)(0x80 | (cp & 0x3F)); }
    else if (n == 3) { out[(*used)++] = (char)(0xE0 | (cp >> 12)); out[(*used)++] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[(*used)++] = (char)(0x80 | (cp & 0x3F)); }
    else { out[(*used)++] = (char)(0xF0 | (cp >> 18)); out[(*used)++] = (char)(0x80 | ((cp >> 12) & 0x3F)); out[(*used)++] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[(*used)++] = (char)(0x80 | (cp & 0x3F)); }
    return 0;
}

static int hex4(const char *s, uint32_t *value) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        char c = s[i];
        int x = c >= '0' && c <= '9' ? c - '0' :
                c >= 'a' && c <= 'f' ? c - 'a' + 10 :
                c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (x < 0) return -1;
        v = (v << 4) | (uint32_t)x;
    }
    *value = v;
    return 0;
}

int json_token_copy_string(const char *json, const json_token_t *token, char *out, size_t out_size) {
    size_t used = 0;
    if (!json || !token || !out || out_size == 0 || token->type != JSON_TOKEN_STRING) return -1;
    for (int i = token->start; i < token->end; ++i) {
        unsigned char ch = (unsigned char)json[i];
        if (ch != '\\') {
            if (used + 1 >= out_size) return -1;
            out[used++] = (char)ch;
            continue;
        }
        if (++i >= token->end) return -1;
        ch = (unsigned char)json[i];
        if (ch == '"' || ch == '\\' || ch == '/') {
            if (used + 1 >= out_size) return -1;
            out[used++] = (char)ch;
        } else if (ch == 'b' || ch == 'f' || ch == 'n' || ch == 'r' || ch == 't') {
            char v = ch == 'b' ? '\b' : ch == 'f' ? '\f' : ch == 'n' ? '\n' : ch == 'r' ? '\r' : '\t';
            if (used + 1 >= out_size) return -1;
            out[used++] = v;
        } else if (ch == 'u') {
            uint32_t cp;
            if (i + 4 >= token->end || hex4(json + i + 1, &cp) != 0) return -1;
            i += 4;
            if (cp >= 0xD800 && cp <= 0xDBFF) {
                uint32_t low;
                if (i + 6 >= token->end || json[i+1] != '\\' || json[i+2] != 'u' ||
                    hex4(json + i + 3, &low) != 0 || low < 0xDC00 || low > 0xDFFF) return -1;
                cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                i += 6;
            } else if (cp >= 0xDC00 && cp <= 0xDFFF) return -1;
            if (put_utf8(out, out_size, &used, cp) != 0) return -1;
        } else return -1;
    }
    out[used] = '\0';
    return (int)used;
}

int json_token_to_int64(const char *json, const json_token_t *token, int64_t *value) {
    char tmp[64], *end;
    long long parsed;
    size_t n;
    if (!json || !token || !value || token->type != JSON_TOKEN_PRIMITIVE) return -1;
    n = (size_t)(token->end - token->start);
    if (n == 0 || n >= sizeof(tmp)) return -1;
    memcpy(tmp, json + token->start, n);
    tmp[n] = '\0';
    parsed = strtoll(tmp, &end, 10);
    if (*end != '\0') return -1;
    *value = (int64_t)parsed;
    return 0;
}
