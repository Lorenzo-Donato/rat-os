#include "core/i18n.h"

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

const char *tr(StrId id)
{
    if ((int)id < 0 || id >= S_COUNT) {
        return "";
    }
    return table[current][id];
}
