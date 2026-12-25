/* The five hints of the API training. An exercise is about one or two
 * words, and the game already knows what each does and how it is written. */
#include <stdio.h>

#include "arena/drills.h"
#include "arena/word_help.h"
#include "core/text.h"
#include "guide/ladder_parts.h"

static void what_words_do(const Drill *d, char *out, size_t size)
{
    char word[32], help[600], line[680];
    for (int i = 0; drill_word(d, i, word, sizeof word); i++) {
        if (word_help_basic(word, help, sizeof help)) {
            snprintf(line, sizeof line, "%s%s: %s\n", i > 0 ? "\n" : "", word, help);
            text_append(out, size, line);
        }
    }
}

static void how_words_are_written(const Drill *d, char *out, size_t size)
{
    char word[32], line[200];
    snprintf(line, sizeof line, "  %s\n", tr(S_MN_D_PARTIAL));
    text_append(out, size, line);
    for (int i = 0; drill_word(d, i, word, sizeof word); i++) {
        const ApiWord *w = api_word(word);
        snprintf(line, sizeof line, "  %s\n", w != NULL && w->usage != NULL ? w->usage : word);
        text_append(out, size, line);
    }
}

static void where_it_is_kept(const Drill *d, char *out, size_t size)
{
    char line[200];
    text_append(out, size, tr(S_MN_D_STRUCTURE));
    if (d->board > 0) {
        text_append(out, size, "\n\n");
        snprintf(line, sizeof line, tr(S_MN_D_BOARD), d->board);
        text_append(out, size, line);
    }
    if (d->memory > 0) {
        text_append(out, size, "\n\n");
        snprintf(line, sizeof line, tr(S_MN_D_MEMORY), d->memory);
        text_append(out, size, line);
    }
}

void ladder_drill_text(int drill, HintLevel level, char *out, size_t size)
{
    out[0] = 0;
    if (drill < 0 || drill >= drill_count()) {
        return;
    }
    const Drill *d = drill_at(drill);
    switch (level) {
    case HINT_CONCEPT: what_words_do(d, out, size); break;
    case HINT_STRATEGY: text_append(out, size, tr(S_MN_D_STRATEGY)); break;
    case HINT_STRUCTURE: where_it_is_kept(d, out, size); break;
    case HINT_PSEUDOCODE: text_append(out, size, d->hint[i18n_lang()]); break;
    case HINT_PARTIAL: how_words_are_written(d, out, size); break;
    default: break;
    }
}
