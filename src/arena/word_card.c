#include "arena/word_card.h"

#include <stdio.h>
#include <string.h>

#include "arena/api_words.h"
#include "arena/run.h"
#include "arena/word_help.h"
#include "core/i18n.h"

/* Adds one formatted line, keeping the count of what would be written,
 * like snprintf, and never writing past size. */
static size_t add(char *out, size_t size, size_t used, const char *fmt, const char *text)
{
    if (used >= size) {
        return used;
    }
    return used + (size_t)snprintf(out + used, size - used, fmt, text);
}

size_t word_card(const char *word, char *out, size_t size)
{
    if (size == 0) {
        return 0;
    }
    out[0] = 0;
    const ApiWord *w = api_word(word);
    char help[512];
    const bool has_help = word_help_basic(word, help, sizeof help);
    if (w == NULL && !has_help) {
        return 0;
    }
    const Lang lang = i18n_lang();
    size_t used = 0;
    used = add(out, size, used, "%s\n", w != NULL && w->usage != NULL ? w->usage : word);
    if (has_help) {
        used = add(out, size, used, "  %s\n", help);
    }
    if (w == NULL) {
        return used;
    }
    /* Where it is used, and the module it comes from, when either says
     * something: a word of every match needs no line. */
    const Module module = module_of_word(w->name);
    if (w->use != USE_ANY || module != MOD_NONE) {
        char line[128] = "";
        if (w->use != USE_ANY) {
            snprintf(line, sizeof line, "%s", tr(w->use == USE_RUN ? S_CARD_WHERE_RUN : S_CARD_WHERE_COLONY));
        }
        if (module != MOD_NONE) {
            const size_t n = strlen(line);
            snprintf(line + n, sizeof line - n, "%s", n > 0 ? " " : "");
            const size_t m = strlen(line);
            snprintf(line + m, sizeof line - m, tr(S_CARD_MODULE), module_name(module));
        }
        used = add(out, size, used, "\n  %s\n", line);
    }
    const char *example = lang == LANG_EN ? "Example:" : "Exemplo:";
    const char *inside = lang == LANG_EN ? "Inside:" : "Por dentro:";
    const char *related = lang == LANG_EN ? "See also:" : "Veja também:";
    if (w->example != NULL) {
        used = add(out, size, used, "\n  %s\n", example);
        for (const char *p = w->example; *p != 0;) {
            size_t len = strcspn(p, "\n");
            char row[128];
            snprintf(row, sizeof row, "    %.*s", (int)len, p);
            used = add(out, size, used, "%s\n", row);
            p += len + (p[len] == '\n');
        }
    }
    if (w->inside[lang] != NULL) {
        used = add(out, size, used, "\n  %s\n", inside);
        used = add(out, size, used, "  %s\n", w->inside[lang]);
    }
    if (w->related != NULL) {
        if (used < size) {
            used += (size_t)snprintf(out + used, size - used, "\n  %s %s\n", related, w->related);
        }
    }
    return used;
}
