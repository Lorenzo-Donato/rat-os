#include "core/text.h"

#include <string.h>

void text_append(char *dst, size_t size, const char *text)
{
    size_t used = strlen(dst);
    size_t n = strlen(text);
    if (used + n >= size) {
        n = size - used - 1;  /* keep what fits; it is for reading */
    }
    memcpy(dst + used, text, n);
    dst[used + n] = 0;
}
