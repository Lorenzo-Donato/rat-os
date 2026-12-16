#ifndef RATOS_UTF8_H
#define RATOS_UTF8_H

#include <stddef.h>
#include <stdint.h>

#define UTF8_REPLACEMENT 0xFFFDu

/* Decodes one codepoint from s. Returns the number of bytes used,
 * or 0 at the end of the string. Malformed input yields U+FFFD and
 * consumes one byte, so a loop over any string always terminates. */
size_t utf8_decode(const char *s, uint32_t *out);

/* Number of codepoints in s. */
size_t utf8_length(const char *s);

/* Writes cp as UTF-8 into buf (at least 5 bytes, NUL-terminated). Returns bytes written. */
size_t utf8_encode(uint32_t cp, char *buf);

#endif
