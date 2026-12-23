#ifndef RATOS_WORD_HELP_H
#define RATOS_WORD_HELP_H

#include "arena/api_words.h"
#include "arena/arena.h"
#include "core/buffer.h"
#include "core/highlight.h"

/* The game's own words as a program writes them, and what each means: the
 * editor shows it for the word under the cursor. */

const char *kind_word(Kind k);    /* "FARM"; "?" if there is none */
const char *item_word(Item item);
const char *trap_word(TrapKind kind);

/* "build(EAST, FARM)"; "-" for nothing. */
void arena_intent_text(const Intent *in, char *out, size_t size);

/* One or two sentences about a function, an on_ event or a constant of the
 * game, with the prices of this moment. False if it is not one of them. */
bool word_help(const Arena *a, const char *word, char *out, size_t size);

/* The same help without a match: no prices, only what the word does.
 * For the catalog of the API, which is read outside a battle. */
bool word_help_basic(const char *word, char *out, size_t size);

/* Where a program is written. The words each place offers differ: the
 * RatStudio has its own small host, and the Arena has the API, less the
 * modules a run did not take. */
typedef enum { WORD_PLACE_STUDIO, WORD_PLACE_ARENA } WordPlace;

typedef enum {
    WORD_FITS,           /* the place offers it */
    WORD_OTHER_PLACE,    /* an API word, written in the RatStudio */
    WORD_MODULE_MISSING, /* the run did not take the module it comes from */
} WordFit;

/* The API word under the cursor: the word itself, or the call that holds
 * the cursor. NULL if there is none, or it is in a comment or a string. */
const ApiWord *word_at_cursor(const Buffer *buf, const KnownWord *words, int word_count);

/* How the word fits the place. locked is what a run still lacks
 * (bot_locks); it is only read in the Arena. *module, if given, receives
 * the missing module. */
WordFit word_fit(const char *word, WordPlace place, unsigned locked, Module *module);

/* The line the editor shows about the word under the cursor: why it is
 * not written here. False if there is nothing to say, or if the program
 * declares that name itself. */
bool word_notice(const Buffer *buf, const KnownWord *words, int word_count, WordPlace place, unsigned locked,
                 char *out, size_t size);

#endif
