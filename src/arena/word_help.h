#ifndef RATOS_WORD_HELP_H
#define RATOS_WORD_HELP_H

#include "arena/arena.h"

/* The game's own words as a program writes them, and what each means: the
 * editor shows it for the word under the cursor. */

const char *kind_word(Kind k);    /* "FARM"; "?" if there is none */
const char *item_word(Item item);
const char *trap_word(TrapKind kind);

/* One or two sentences about a function, an on_ event or a constant of the
 * game, with the prices of this moment. False if it is not one of them. */
bool word_help(const Arena *a, const char *word, char *out, size_t size);

/* The same help without a match: no prices, only what the word does.
 * For the catalog of the API, which is read outside a battle. */
bool word_help_basic(const char *word, char *out, size_t size);

#endif
