#ifndef RATOS_TEXT_H
#define RATOS_TEXT_H

#include <stddef.h>

/* Adds text to the end of dst, which holds size bytes; what does not fit
 * is left out. */
void text_append(char *dst, size_t size, const char *text);

#endif
