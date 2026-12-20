#ifndef RATOS_COMPLETE_H
#define RATOS_COMPLETE_H

#include "core/buffer.h"
#include "core/highlight.h"

/* Autocomplete: what the word at the cursor could become. Suggestions
 * come from the game's functions, the names already in the file, the
 * keywords of C and a few blocks (for, while, if, main). */

#define COMPLETE_MAX 24

typedef enum { SUGGEST_NAME, SUGGEST_FUNCTION, SUGGEST_KEYWORD, SUGGEST_BLOCK } SuggestKind;

typedef struct {
    SuggestKind kind;
    char name[40];
    const char *usage;  /* "look(x, y)", or NULL */
    const char *body;   /* SUGGEST_BLOCK: the text, with $ where the cursor goes */
} Suggestion;

typedef struct {
    int prefix;         /* codepoints already written */
    int count;
    Suggestion at[COMPLETE_MAX];
} Suggestions;

/* Fills out for the cursor. With less than min_prefix characters written,
 * or inside a comment or a string, there is nothing to suggest. */
void complete_find(const Buffer *buf, const KnownWord *words, int word_count, int min_prefix, Suggestions *out);

/* Writes the suggestion in place of the prefix, as one undo step. */
bool complete_accept(Buffer *buf, const Suggestions *list, int chosen);

/* The known function whose call holds the cursor, inside its parentheses,
 * or NULL. Comments and strings are not calls. */
const KnownWord *complete_call_at(const Buffer *buf, const KnownWord *words, int word_count);

/* True if the text names it as something of its own: a function being
 * defined, a variable, a parameter, a field. A call alone does not count.
 * Comments and strings are not read, and when in doubt it says yes: better
 * to stay quiet than to call the player's name the game's. */
bool complete_declared(const Buffer *buf, const char *name);

/* Copies the call signature of usage, up to its body or a newline.
 * Returns false if the word has no signature to show. */
bool complete_signature(const KnownWord *word, char *out, size_t size);

/* Copies base to out and, with a goal, marks it HL_GOAL or adds it as a new
 * word. out holds base_count + 1 entries. Returns how many words out holds. */
int complete_words_goal(const KnownWord *base, int base_count, const char *goal, KnownWord *out);

#endif
