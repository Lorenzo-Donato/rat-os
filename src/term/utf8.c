#include "term/utf8.h"

size_t utf8_decode(const char *s, uint32_t *out)
{
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] == 0) {
        *out = 0;
        return 0;
    }
    if (p[0] < 0x80) {
        *out = p[0];
        return 1;
    }

    size_t len;
    uint32_t cp;
    uint32_t min;
    if ((p[0] & 0xE0) == 0xC0) {
        len = 2; cp = p[0] & 0x1Fu; min = 0x80;
    } else if ((p[0] & 0xF0) == 0xE0) {
        len = 3; cp = p[0] & 0x0Fu; min = 0x800;
    } else if ((p[0] & 0xF8) == 0xF0) {
        len = 4; cp = p[0] & 0x07u; min = 0x10000;
    } else {
        *out = UTF8_REPLACEMENT;
        return 1;
    }

    for (size_t i = 1; i < len; i++) {
        if ((p[i] & 0xC0) != 0x80) {
            *out = UTF8_REPLACEMENT;
            return 1;
        }
        cp = (cp << 6) | (p[i] & 0x3Fu);
    }
    if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
        *out = UTF8_REPLACEMENT;
        return 1;
    }
    *out = cp;
    return len;
}

size_t utf8_length(const char *s)
{
    size_t n = 0;
    uint32_t cp;
    size_t used;
    while ((used = utf8_decode(s, &cp)) > 0) {
        s += used;
        n++;
    }
    return n;
}

size_t utf8_encode(uint32_t cp, char *buf)
{
    size_t n;
    if (cp < 0x80) {
        buf[0] = (char)cp;
        n = 1;
    } else if (cp < 0x800) {
        buf[0] = (char)(0xC0 | (cp >> 6));
        buf[1] = (char)(0x80 | (cp & 0x3F));
        n = 2;
    } else if (cp < 0x10000) {
        buf[0] = (char)(0xE0 | (cp >> 12));
        buf[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        buf[2] = (char)(0x80 | (cp & 0x3F));
        n = 3;
    } else {
        buf[0] = (char)(0xF0 | (cp >> 18));
        buf[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        buf[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        buf[3] = (char)(0x80 | (cp & 0x3F));
        n = 4;
    }
    buf[n] = 0;
    return n;
}
