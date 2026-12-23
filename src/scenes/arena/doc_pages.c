#include "scenes/arena/doc_pages.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "arena/word_help.h"
#include "core/i18n.h"
#include "scenes/arena/doc_parts.h"

#define PAGE_COUNT (DOC_API_PAGES + DOC_RULE_PAGES + DOC_BATTLE_PAGES)

static const DocPage *page_at(int page)
{
    if (page < DOC_API_PAGES) return &doc_api_pages[page];
    page -= DOC_API_PAGES;
    return page < DOC_RULE_PAGES ? &doc_rule_pages[page] : &doc_battle_pages[page - DOC_RULE_PAGES];
}

/* The catalog: every word the API knows, from the game's own table
 * (bot_words) and its short help (word_help_basic). It is made when first
 * needed and remade when the language changes, so a new function cannot
 * be forgotten here. */
#define CATALOG_BYTES 48000

static char catalog[CATALOG_BYTES];
static Lang catalog_lang = LANG_COUNT;

/* One entry: the name, then its help wrapped under it, at most 60 wide
 * (the tests refuse lines starting with spaces past 62). */
static void catalog_put(size_t *used, const char *name, const char *help)
{
    char line[128];
    int len = snprintf(line, sizeof line, "  %s -", name);
    for (const char *p = help; *p != 0;) {
        while (*p == ' ') {
            p++;
        }
        const char *word = p;
        while (*p != 0 && *p != ' ') {
            p++;
        }
        int n = (int)(p - word);
        if (n == 0) {
            break;
        }
        if (len + 1 + n >= 60) {
            *used += (size_t)snprintf(catalog + *used, sizeof catalog - *used, "%s\n", line);
            len = snprintf(line, sizeof line, "    ");
        }
        len += snprintf(line + len, sizeof line - (size_t)len, " %.*s", n, word);
        if (len > (int)sizeof line - 1) {
            len = (int)sizeof line - 1;
        }
    }
    *used += (size_t)snprintf(catalog + *used, sizeof catalog - *used, "%s\n", line);
    if (*used > sizeof catalog - 1) {
        *used = sizeof catalog - 1;
    }
}

static const char *catalog_body(void)
{
    if (catalog_lang == i18n_lang()) {
        return catalog;
    }
    catalog_lang = i18n_lang();
    int count = 0;
    const KnownWord *words = bot_words(&count);
    size_t used = (size_t)snprintf(catalog, sizeof catalog, "%s\n\n",
        i18n_lang() == LANG_EN
        ? "Every word the API knows, from the game's own table: the name, then what it does."
        : "Todas as palavras que a API conhece, da própria tabela do jogo: o nome e o que ela faz.");
    for (int i = 0; i < count && used + 800 < sizeof catalog; i++) {
        char help[512];
        if (!word_help_basic(words[i].name, help, sizeof help) || help[0] == 0) {
            snprintf(help, sizeof help, "%s", words[i].usage != NULL ? words[i].usage : words[i].name);
        }
        catalog_put(&used, words[i].name, help);
    }
    return catalog;
}

int arena_doc_run(void)
{
    int i = arena_doc_count() - 1;
    while (i > 0 && strncmp(page_at(i)->title[LANG_PT], "Run:", 4) != 0) {
        i--;
    }
    return i;
}

int arena_doc_count(void)
{
    return PAGE_COUNT;
}

int arena_doc_catalog(void)
{
    return PAGE_COUNT - 1;
}

const char *arena_doc_title(int page)
{
    return page >= 0 && page < PAGE_COUNT ? page_at(page)->title[i18n_lang()] : "";
}

const char *arena_doc_body(int page)
{
    if (page == arena_doc_catalog()) {
        return catalog_body();
    }
    return page >= 0 && page < PAGE_COUNT ? page_at(page)->body[i18n_lang()] : "";
}
