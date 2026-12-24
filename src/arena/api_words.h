#ifndef RATOS_API_WORDS_H
#define RATOS_API_WORDS_H

#include "core/highlight.h"
#include "core/i18n.h"

/* One word of the game's API, in the only place that knows it: the name,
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

/* Where a word can be used. Every API word is in every Arena match; some
 * only do their job where the colony rules run, and some only in a run.
 * A word of a module also needs the module, which the card says apart. */
typedef enum {
    USE_ANY,    /* fields, battles and runs */
    USE_COLONY, /* where the colony rules run: battles, runs, some fields */
    USE_RUN,    /* in a run */
} WordUse;

typedef struct {
    const char *name;
    const char *usage;              /* "look(x, y)"; NULL for a constant */
    Highlight tone;
    HelpKind help_kind;
    WordUse use;
    int value;                      /* the Kind, Item, TrapKind... of a dynamic word */
    const char *help[LANG_COUNT];   /* HELP_STATIC only */
    const char *example;            /* the card's example, or NULL */
    const char *inside[LANG_COUNT]; /* the card's "Inside", or NULL */
    const char *related;            /* the card's "See also", or NULL */
} ApiWord;

/* Every word, in the order of the host: functions, constants, callbacks.
 * They are written by subject in the words_*.c files. */
const ApiWord *api_words(int *count);
const ApiWord *api_word(const char *name);

/* The same words as the editor knows them, for highlight and completion.
 * Built once from the words above. */
const KnownWord *bot_words(int *count);

/* For the tests: every name once, every static help in both languages, and
 * every dynamic word with its value in range. */
bool api_words_complete(void);

#endif
