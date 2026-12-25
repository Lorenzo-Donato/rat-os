#include "vm/lib.h"

#include <stdio.h>
#include <string.h>

#include "vm/memory.h"

enum { LIB_STRLEN, LIB_STRCMP, LIB_STRNCMP, LIB_STRCPY, LIB_STRCAT, LIB_STRCHR, LIB_MEMSET, LIB_MEMCPY, LIB_ATOI, LIB_ABS, LIB_COUNT };

static const LibFunc functions[LIB_COUNT] = {
    [LIB_STRLEN] = {"strlen", T_SIZE, 1, {T_CHAR_PTR}},
    [LIB_STRCMP] = {"strcmp", T_INT, 2, {T_CHAR_PTR, T_CHAR_PTR}},
    [LIB_STRNCMP] = {"strncmp", T_INT, 3, {T_CHAR_PTR, T_CHAR_PTR, T_SIZE}},
    [LIB_STRCPY] = {"strcpy", T_CHAR_PTR, 2, {T_CHAR_PTR, T_CHAR_PTR}},
    [LIB_STRCAT] = {"strcat", T_CHAR_PTR, 2, {T_CHAR_PTR, T_CHAR_PTR}},
    [LIB_STRCHR] = {"strchr", T_CHAR_PTR, 2, {T_CHAR_PTR, T_INT}},
    [LIB_MEMSET] = {"memset", T_VOID_PTR, 3, {T_VOID_PTR, T_INT, T_SIZE}},
    [LIB_MEMCPY] = {"memcpy", T_VOID_PTR, 3, {T_VOID_PTR, T_VOID_PTR, T_SIZE}},
    [LIB_ATOI] = {"atoi", T_INT, 1, {T_CHAR_PTR}},
    [LIB_ABS] = {"abs", T_INT, 1, {T_INT}},
};

int lib_find(const char *name)
{
    for (int i = 0; i < LIB_COUNT; i++) {
        if (strcmp(functions[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

const LibFunc *lib_at(int i)
{
    return &functions[i];
}

/* --- texts --------------------------------------------------------------------- */

static int32_t byte_at(int32_t addr, int i, const Node *at)
{
    return mem_load(mem_offset(addr, i, 1, at), 1, at);
}

static int text_length(int32_t addr, const Node *at)
{
    int n = 0;
    while (byte_at(addr, n, at) != 0) {
        n++;
    }
    return n;
}

/* Copies with the final \0. */
static int copy_text(int32_t to, int32_t from, const Node *at)
{
    int n = text_length(from, at);
    for (int i = 0; i <= n; i++) {
        mem_store(mem_offset(to, i, 1, at), i < n ? byte_at(from, i, at) : 0, 1, at);
    }
    return n;
}

static int compare(int32_t a, int32_t b, uint32_t most, int *work, const Node *at)
{
    for (uint32_t i = 0; i < most; i++) {
        uint8_t x = (uint8_t)byte_at(a, (int)i, at);
        uint8_t y = (uint8_t)byte_at(b, (int)i, at);
        *work = (int)i;
        if (x != y || x == 0) {
            return x < y ? -1 : x > y;
        }
    }
    return 0;
}

static int32_t find_char(int32_t text, char wanted, int *work, const Node *at)
{
    for (int i = 0;; i++) {
        char c = (char)byte_at(text, i, at);
        *work = i;
        if (c == wanted) {
            return mem_offset(text, i, 1, at);
        }
        if (c == 0) {
            return 0;
        }
    }
}

static int32_t number_in(int32_t text, int *work, const Node *at)
{
    int i = 0;
    int64_t value = 0;
    while (byte_at(text, i, at) == ' ' || byte_at(text, i, at) == '\t') {
        i++;
    }
    bool minus = byte_at(text, i, at) == '-';
    i += minus || byte_at(text, i, at) == '+';
    for (int32_t c; (c = byte_at(text, i, at)) >= '0' && c <= '9' && value <= INT32_MAX; i++) {
        value = value * 10 + (c - '0');
    }
    *work = i;
    value = minus ? -value : value;
    return value > INT32_MAX ? INT32_MAX : value < INT32_MIN ? INT32_MIN : (int32_t)value;
}

int32_t lib_call(int i, const int32_t *args, const Node *at, int *work)
{
    int32_t a = args[0];
    *work = 0;
    switch (i) {
    case LIB_STRLEN: return *work = text_length(a, at);
    case LIB_STRCMP: return compare(a, args[1], UINT32_MAX, work, at);
    case LIB_STRNCMP: return compare(a, args[1], (uint32_t)args[2], work, at);
    case LIB_STRCPY: *work = copy_text(a, args[1], at); return a;
    case LIB_STRCAT: *work = copy_text(mem_offset(a, text_length(a, at), 1, at), args[1], at); return a;
    case LIB_STRCHR: return find_char(a, (char)args[1], work, at);
    case LIB_MEMSET: {
        uint32_t len = (uint32_t)args[2];
        for (uint32_t k = 0; k < len; k++) {
            mem_store(mem_offset(a, (int64_t)k, 1, at), args[1], 1, at);
        }
        *work = (int)len;
        return a;
    }
    case LIB_MEMCPY:
        mem_copy(a, args[1], args[2], at);
        *work = args[2] > 0 ? args[2] : 0;
        return a;
    case LIB_ATOI: return number_in(a, work, at);
    default: return a < 0 ? (int32_t)(0u - (uint32_t)a) : a;
    }
}

/* --- printf -------------------------------------------------------------------- */

int lib_specifier(const char *s)
{
    int i = 0;
    i += s[i] == '-' || s[i] == '0';
    for (int digits = 0; digits < 2 && s[i] >= '0' && s[i] <= '9'; digits++) {
        i++;
    }
    if (s[i] == 'l' && s[i + 1] && strchr("fFeEgG", s[i + 1])) return i + 2;
    if (s[i] && strchr("hlz", s[i]))
        return s[i + 1] && strchr("diuoxX", s[i + 1]) ? i + 2 : 0;
    if (s[i] == '.' && s[i + 1] >= '0' && s[i + 1] <= '9') {
        i += 2;
        i += s[i] >= '0' && s[i] <= '9';
        return s[i] && strchr("sdiuoxXfFeEgG", s[i]) ? i + 1 : 0;
    }
    return s[i] != 0 && strchr("diuocsxXpfFeEgG", s[i]) != NULL ? i + 1 : 0;
}

const char *lib_format(const char *spec, int length, int32_t value, const Node *at)
{
    static char text[1024];
    static char out[1200];
    char format[12];
    char letter = spec[length - 1];
    /* Pass only the VM's promoted 32-bit integer to the host formatter. */
    char modifier = length > 1 ? spec[length - 2] : 0;
    if (modifier == 'l' || modifier == 'h' || modifier == 'z') {
        snprintf(format, sizeof format, "%%%.*s%c", length - 2, spec, letter);
        if (modifier == 'h') value = letter == 'i' || letter == 'd' ? (int16_t)value : (uint16_t)value;
    } else {
        snprintf(format, sizeof format, "%%%.*s", length, spec);
    }
    if (letter == 'p') {
        snprintf(out, sizeof out, "0x%X", (unsigned)value);
    } else if (letter == 's') {
        const char *dot = memchr(spec, '.', (size_t)length);
        int most = dot == NULL ? (int)sizeof text - 1 : dot[2] == 's' ? dot[1] - '0' : (dot[1] - '0') * 10 + dot[2] - '0';
        int n = 0;
        for (int32_t c; n < most && (c = byte_at(value, n, at)) != 0; n++) {
            text[n] = (char)c;
        }
        text[n] = 0;
        snprintf(out, sizeof out, format, text);
    } else if (strchr("uoxX", letter) != NULL) {
        snprintf(out, sizeof out, format, (unsigned)value);
    } else {
        snprintf(out, sizeof out, format, value);
    }
    return out;
}
