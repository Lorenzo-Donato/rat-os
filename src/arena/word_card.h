#ifndef RATOS_WORD_CARD_H
#define RATOS_WORD_CARD_H

#include <stddef.h>

/* A quick card about one word of the API, for the terminal and the docs:
 * its signature, what it does, an example, how it works inside and what
 * to read next. The text is in the current language, one line per row,
 * separated by newlines. Returns the bytes written, like snprintf; 0 when
 * the word is not one of the game's. */
size_t word_card(const char *word, char *out, size_t size);

#endif
