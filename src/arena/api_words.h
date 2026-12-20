#ifndef RATOS_API_WORDS_H
#define RATOS_API_WORDS_H

#include "core/highlight.h"
#include "core/i18n.h"

/* One word of the game's API, in the only table that knows it: the name,
 * how it is written, the color of the editor, what it does and the extra
 * lines of its card.
 *
 * A word whose text needs the numbers of the moment (a work's price, an
 * item's, a spell's charge) keeps help_kind and value, and word_help()
 * builds the text from the arena. Every other word carries its own text. */
typedef enum {
    HELP_STATIC,
    HELP_KIND,
    HELP_ITEM,
    HELP_TRAP,
    HELP_VOCATION,
    HELP_ROUND,
    HELP_SPELL,
    HELP_TECH,
} HelpKind;

typedef struct {
    const char *name;
    const char *usage;              /* "look(x, y)"; NULL for a constant */
    Highlight tone;
    HelpKind help_kind;
    int value;                      /* the Kind, Item, TrapKind... of a dynamic word */
    const char *help[LANG_COUNT];   /* HELP_STATIC only */
    const char *example;            /* the card's example, or NULL */
    const char *inside[LANG_COUNT]; /* the card's "Inside", or NULL */
    const char *related;            /* the card's "See also", or NULL */
} ApiWord;

/* The table, in the order of the host: functions, constants, callbacks. */
const ApiWord *api_words(int *count);
const ApiWord *api_word(const char *name);

/* The same words as the editor knows them, for highlight and completion.
 * Built once from the table above. */
const KnownWord *bot_words(int *count);

/* For the tests: every name once, every static help in both languages, and
 * every dynamic word with its value in range. */
bool api_words_complete(void);

#endif
