/* The API as the game tells it: one row per word, by subject, in the
 * words_*.c files. Here they go in the order of the host: functions,
 * constants and callbacks. The editor takes name, usage and tone from
 * them; the F4 catalog and the word cards take the help; word_help() takes
 * the kind and value of the words whose numbers come from the arena. */
#include "arena/api_words.h"

#include <string.h>

#include "arena/bot.h"
#include "arena/words_parts.h"

#define WORDS_MAX 320

static const WordTopic *const topics[] = {
    &words_rat,
    &words_map,
    &words_acts,
    &words_colony,
    &words_works,
    &words_items,
    &words_wilds,
    &words_rounds,
    &words_callbacks,
};

#define TOPICS (sizeof topics / sizeof topics[0])

static const ApiWord *written_word(const char *name)
{
    for (size_t t = 0; t < TOPICS; t++) {
        for (size_t i = 0; i < topics[t]->count; i++) {
            if (strcmp(topics[t]->words[i].name, name) == 0) {
                return &topics[t]->words[i];
            }
        }
    }
    return NULL;
}

const ApiWord *api_words(int *count)
{
    static ApiWord table[WORDS_MAX];
    static int total;
    if (total == 0) {
        const char *name;
        for (int i = 0; (name = bot_word_name(i)) != NULL && total < WORDS_MAX; i++) {
            const ApiWord *w = written_word(name);
            if (w != NULL) { /* the tests ask for every one */
                table[total++] = *w;
            }
        }
    }
    *count = total;
    return table;
}

const ApiWord *api_word(const char *word)
{
    int total;
    const ApiWord *table = api_words(&total);
    for (int i = 0; i < total; i++) {
        if (strcmp(table[i].name, word) == 0) {
            return &table[i];
        }
    }
    return NULL;
}

/* The editor wants only the three fields it uses; they point into the
 * words above and live as long as the program. */
const KnownWord *bot_words(int *count)
{
    static KnownWord words[WORDS_MAX];
    static bool ready;
    int total;
    const ApiWord *table = api_words(&total);
    if (!ready) {
        for (int i = 0; i < total; i++) {
            words[i] = (KnownWord){table[i].name, table[i].usage, table[i].tone};
        }
        ready = true;
    }
    *count = total;
    return words;
}

/* The text of a word that has its own is there in both languages, and one
 * was not left as a copy of the other. */
static bool translated(const ApiWord *w)
{
    const char *pt = w->help[LANG_PT], *en = w->help[LANG_EN];
    return pt != NULL && en != NULL && pt[0] != 0 && en[0] != 0 && strcmp(pt, en) != 0;
}

/* The others take it from what they name. */
static bool names_something(const ApiWord *w)
{
    const int v = w->value;
    switch (w->help_kind) {
    case HELP_KIND: return v > KIND_NONE && v < KIND_END;
    case HELP_ITEM: return v > ITEM_NONE && v < ITEM_COUNT;
    case HELP_TRAP: return v > TRAP_NONE && v < TRAP_COUNT;
    case HELP_VOCATION: return v > VOCATION_NONE && v < VOCATION_COUNT;
    case HELP_ROUND: return v >= ROUND_CALM && v < ROUND_KINDS;
    case HELP_SPELL: return v > SPELL_NONE && v < SPELL_COUNT;
    case HELP_TECH: return v >= TECH_MAP && v < TECH_COUNT;
    case HELP_STATIC: break;
    }
    return false;
}

bool api_words_complete(void)
{
    int total;
    const ApiWord *table = api_words(&total);
    size_t written = 0;
    for (size_t t = 0; t < TOPICS; t++) {
        written += topics[t]->count;
    }
    if (written != (size_t)total) {
        return false; /* a word that the host does not have, or one written twice */
    }
    for (int i = 0; i < total; i++) {
        const ApiWord *w = &table[i];
        if (w->name == NULL || w->name[0] == 0 || api_word(w->name) != w) {
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (strcmp(w->name, table[j].name) == 0) {
                return false;
            }
        }
        const bool own = w->help[LANG_PT] != NULL || w->help[LANG_EN] != NULL;
        if (w->help_kind == HELP_STATIC ? !translated(w) : own || !names_something(w)) {
            return false;
        }
    }
    return true;
}
