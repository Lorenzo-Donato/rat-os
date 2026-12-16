#include "core/i18n.h"

#include <stdlib.h>
#include <string.h>

static Lang current = LANG_PT;

static const char *const table[LANG_COUNT][S_COUNT] = {
    [LANG_PT] = {
#define RATOS_STRING_PT(id, pt, en) [id] = pt,
        RATOS_STRINGS(RATOS_STRING_PT)
#undef RATOS_STRING_PT
    },
    [LANG_EN] = {
#define RATOS_STRING_EN(id, pt, en) [id] = en,
        RATOS_STRINGS(RATOS_STRING_EN)
#undef RATOS_STRING_EN
    },
};

void i18n_set_lang(Lang lang)
{
    if (lang >= 0 && lang < LANG_COUNT) {
        current = lang;
    }
}

Lang i18n_lang(void)
{
    return current;
}

const char *i18n_lang_code(Lang lang)
{
    return lang == LANG_EN ? "EN" : "PT";
}

/* --- key names ------------------------------------------------------------------ */

static bool ctrl_keys;
static char *renamed[LANG_COUNT][S_COUNT]; /* made when first asked for */

void i18n_show_ctrl_keys(bool show)
{
    ctrl_keys = show;
}

static bool digit(char c)
{
    return c >= '0' && c <= '9';
}

/* "F10" is Ctrl+0. */
static bool names_focus(const char *text, const char *p)
{
    return strncmp(p, "F10", 3) == 0 && (p == text || p[-1] == ' ') && !digit(p[3]);
}

/* "F5", but not the one in F12, Ctrl+F5 or 0xF5. */
static bool names_key(const char *text, const char *p)
{
    char before = p > text ? p[-1] : ' ';
    bool alone = before == ' ' || before == '(' || before == '/' || before == '\n' || before == '"';
    return p[0] == 'F' && p[1] >= '1' && p[1] <= '9' && !digit(p[2]) && alone;
}

void i18n_key_names(const char *text, char *out, size_t size)
{
    size_t n = 0;
    for (const char *p = text; *p != 0 && n + 1 < size; p++) {
        bool focus = ctrl_keys && names_focus(text, p);
        out[n++] = focus || (ctrl_keys && names_key(text, p)) ? '^' : *p;
        p += focus; /* the 1 goes away: ^0 */
    }
    out[n] = 0;
}

const char *tr(StrId id)
{
    if ((int)id < 0 || id >= S_COUNT) {
        return "";
    }
    const char *text = table[current][id];
    if (!ctrl_keys || strchr(text, 'F') == NULL) {
        return text;
    }
    char **slot = &renamed[current][id];
    if (*slot == NULL && (*slot = malloc(strlen(text) + 1)) != NULL) {
        i18n_key_names(text, *slot, strlen(text) + 1);
    }
    return *slot != NULL ? *slot : text;
}
