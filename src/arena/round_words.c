#include "arena/round_words.h"

#include <stdio.h>
#include <string.h>

#define MAX_WORDS 160

typedef struct {
    int when;           /* a RoundKind or a Spell */
    const char *word;
    Highlight tone;
} Change;

static const Change by_round[] = {
    {ROUND_JAMMING, "nearest_x", HL_DOWN}, {ROUND_JAMMING, "nearest_y", HL_DOWN}, {ROUND_JAMMING, "route", HL_DOWN},
    {ROUND_JAMMING, "look", HL_UP},        {ROUND_DROUGHT, "FARM", HL_DOWN},      {ROUND_DROUGHT, "gather", HL_UP},
    {ROUND_COLD, "recruit", HL_DOWN},      {ROUND_COLD, "INN", HL_UP},            {ROUND_SWARM, "TOWER", HL_UP},
    {ROUND_SWARM, "SOLDIER", HL_UP},       {ROUND_SWARM, "attack", HL_UP},        {ROUND_BLACKOUT, "remember", HL_UP},
    {ROUND_BLACKOUT, "recall", HL_UP},     {ROUND_BLACKOUT, "share", HL_UP},      {ROUND_BLACKOUT, "shared", HL_UP},
    {ROUND_CAVE_IN, "dig", HL_UP},         {ROUND_OPENING, "route", HL_UP},       {ROUND_FEAST, "SCOUT", HL_UP},
    {ROUND_FEAST, "gather", HL_UP},
};

static const Change by_spell[] = {
    {SPELL_FLOW, "gather", HL_UP},    {SPELL_RUSH, "attack", HL_UP},  {SPELL_RUSH, "gather", HL_DOWN},
    {SPELL_SHIELD, "attack", HL_DOWN}, {SPELL_FORK, "recruit", HL_DOWN},
};

static const char *const on_sale[BUILD_END] = {NULL, "STORE", "FARM", "TOWER", "BARRACKS", "LAB", "RADAR", "FENCE", "INN", "PIPE"};

static void paint(KnownWord *words, int count, const char *name, Highlight tone)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(words[i].name, name) == 0) {
            words[i].tone = tone;
        }
    }
}

static void apply(KnownWord *words, int count, const Change *list, size_t n, int when)
{
    for (size_t i = 0; i < n; i++) {
        if (list[i].when == when) {
            paint(words, count, list[i].word, list[i].tone);
        }
    }
}

const KnownWord *round_words(const Arena *a, int *count)
{
    static KnownWord words[MAX_WORDS];
    const KnownWord *plain = bot_words(count);
    if (a->goal_kind != GOAL_RIVAL || a->outcome != OUTCOME_RUNNING || *count > MAX_WORDS) {
        return plain;
    }
    const Colony *c = &a->colony[SIDE_COLONY];
    memcpy(words, plain, sizeof words[0] * (size_t)*count);
    apply(words, *count, by_round, sizeof by_round / sizeof by_round[0], (int)a->now);
    if (a->now == ROUND_SALE && kind_is_building(a->on_sale)) {
        paint(words, *count, on_sale[a->on_sale], HL_UP);
    }
    if (a->contract.kind != CONTRACT_NONE && !c->answered) {
        paint(words, *count, "answer", HL_UP);
    }
    if (a->colony[SIDE_RIVAL].spell == SPELL_RUSH) {
        paint(words, *count, "SHIELD", HL_UP);
    }
    apply(words, *count, by_spell, sizeof by_spell / sizeof by_spell[0], (int)c->spell); /* a spell of one's own has the last word */
    return words;
}

/* The first byte of the line out of order, or -1. */
static int down_at(const unsigned char *kinds, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (kinds[i] == HL_DOWN) {
            return (int)i;
        }
    }
    return -1;
}

static void search(const WtNode *n, const KnownWord *words, int count, RoundHit *out)
{
    bool in_comment = false;
    int number = 1;
    for (const char *p = n->text; p != NULL && *p != 0; number++) {
        char line[BUFFER_LINE_BYTES];
        unsigned char kinds[BUFFER_LINE_BYTES] = {0};
        size_t len = strcspn(p, "\n");
        snprintf(line, sizeof line, "%.*s", (int)len, p);
        highlight_line(line, kinds, &in_comment, words, count);
        int at = down_at(kinds, strlen(line));
        if (at >= 0 && out->line == 0) {
            size_t w = strspn(line + at, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789");
            snprintf(out->word, sizeof out->word, "%.*s", (int)w, line + at);
            snprintf(out->path, sizeof out->path, "%s", n->path);
            out->line = number;
        } else if (at >= 0) {
            out->more++;
        }
        p = p[len] != 0 ? p + len + 1 : NULL;
    }
}

bool round_hit(const Worktree *wt, const Arena *a, RoundHit *out)
{
    int count;
    const KnownWord *words = round_words(a, &count);
    memset(out, 0, sizeof *out);
    for (int i = 0; i < wt->count; i++) {
        const WtNode *n = &wt->nodes[i];
        if (!n->is_dir && bot_is_source(n->path)) {
            search(n, words, count, out);
        }
    }
    return out->line > 0;
}
