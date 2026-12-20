#include "arena/match_save.h"

#include "arena/run.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEAD "match 4 %zu %zu %zu %d %08x %d %d\n"

typedef struct {
    char *out;
    size_t size, used;
} Text;

static void put(Text *t, const char *s)
{
    const size_t n = strlen(s);
    if (t->used + n < t->size) {
        memcpy(t->out + t->used, s, n + 1);
    }
    t->used += n;
}

/* Two digits a byte, and "z12_" for a run of zeros: most of it is. */
static void put_blob(Text *t, const void *data, size_t size)
{
    const unsigned char *p = data;
    char word[24];
    for (size_t i = 0; i < size;) {
        size_t zeros = 0;
        while (i + zeros < size && p[i + zeros] == 0) {
            zeros++;
        }
        if (zeros > 2) {
            snprintf(word, sizeof word, "z%zx_", zeros);
            i += zeros;
        } else {
            snprintf(word, sizeof word, "%02x", p[i]);
            i++;
        }
        put(t, word);
    }
    put(t, "\n");
}

static int digit(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/* One line into data. Where the next begins, or NULL if it does not fit. */
static const char *get_blob(const char *s, void *data, size_t size)
{
    unsigned char *p = data;
    size_t n = 0;
    while (*s != '\n') {
        if (*s == 'z') {
            char *end;
            const unsigned long zeros = strtoul(s + 1, &end, 16);
            if (*end != '_' || zeros > size - n) {
                return NULL;
            }
            memset(p + n, 0, zeros);
            n += zeros;
            s = end + 1;
        } else {
            const int high = digit(s[0]);
            const int low = high >= 0 ? digit(s[1]) : -1;
            if (low < 0 || n >= size) {
                return NULL;
            }
            p[n++] = (unsigned char)(high * 16 + low);
            s += 2;
        }
    }
    return n == size ? s + 1 : NULL;
}

/* Portable replay transcript. Zero unit rows are implicit. Never dump
 * pointers, player source, padding or private VM state. */
size_t match_export(const Match *m, char *out, size_t size)
{
    Text t = {out, size, 0};
    const MatchStart *start = &m->start;
    const BattleSetup *b = &start->setup;
    const RivalSlips *s = &start->slips;
    char row[256];
    if (m->arena.turn < 0 || m->arena.turn > MATCH_MAX_TURNS) return 0;
    put(&t, "RatOS-replay 1\nmap ");
    put(&t, start->scenario && start->scenario->id ? start->scenario->id : "battle");
    snprintf(row, sizeof row, " %u %d %d %d %d %d %d %u %d %d %d\n",
             (unsigned)start->seed, b->size, b->terrain, b->pace, b->faults, b->legacy,
             b->run, (unsigned)b->luck, m->arena.field.enabled, b->lesson, m->arena.turn);
    put(&t, row);
    snprintf(row, sizeof row, "players %d %d %d %d %d %d %d %d\n", start->rival, start->ally,
             s->wrong, s->broken, s->turns, s->reaction, s->lost, s->writing);
    put(&t, row);
    for (int c = 0; c < COLONIES; c++) {
        snprintf(row, sizeof row, "start %d %d %u %d\n", c, b->start[c].bytes, b->start[c].techs, b->start[c].forecast);
        put(&t, row);
    }
    for (int k = 0; k < m->arena.turn; k++) {
        const TurnInput *in = &m->inputs[k];
        snprintf(row, sizeof row, "turn %d %d\n", k, in->stumbled);
        put(&t, row);
        for (int c = 0; c < COLONIES; c++) {
            const ColonyOrder *o = &in->orders[c];
            snprintf(row, sizeof row, "order %d %d %d %d %d %d %d %d %d %d %d %d\n",
                     c, in->pick[c], o->recruit, o->research, o->line, o->cast, o->thrift,
                     o->craft, o->adopt, o->sorted, o->sort_steps, o->held);
            put(&t, row);
        }
        for (int i = 0; i < ARENA_MAX_UNITS; i++) {
            const Intent *a = &in->intents[i];
            if (!a->kind && !a->dir && !a->line && !a->what && !in->faults[i] &&
                !in->leaks[i] && !in->takes[i] && !in->steps[i]) continue;
            snprintf(row, sizeof row, "unit %d %d %d %d %d %d %d %d %d\n", i, a->kind,
                     a->dir, a->line, a->what, in->faults[i], in->leaks[i], in->takes[i], in->steps[i]);
            put(&t, row);
        }
    }
    snprintf(row, sizeof row, "result %d %d\n", m->arena.outcome, m->arena.way);
    put(&t, row);
    return t.used;
}

size_t match_save(const Match *m, char *out, size_t size)
{
    Text t = {out, size, 0};
    char head[160];
    snprintf(head, sizeof head, HEAD, sizeof(MatchStart), sizeof(TurnInput), sizeof(Arena), m->arena.turn, (unsigned)arena_hash(&m->arena),
             m->rival_back, m->steps);
    put(&t, head);
    put_blob(&t, &m->start, sizeof m->start);
    put_blob(&t, &m->arena, sizeof m->arena); /* with what the programs remember, which no input tells */
    for (int i = 0; i <= m->arena.turn && i < MATCH_MAX_TURNS; i++) { /* the next one has the cards already taken */
        put_blob(&t, &m->inputs[i], sizeof m->inputs[i]);
    }
    return t.used;
}

static bool same_version(const char *text, int *turns, unsigned *hash, Match *m, size_t *bytes)
{
    size_t start = 0;
    size_t input = 0;
    int version = 0;
    if (sscanf(text, "match %d %zu %zu %zu %d %08x %d %d", &version, &start, &input, bytes, turns, hash,
               &m->rival_back, &m->steps) != 8) return false;
    const bool layout = (version == 1 && *bytes == offsetof(Arena, field)) || (version == 2 && *bytes == offsetof(Arena, evolution)) ||
                        ((version == 3 || version == 4) && *bytes == sizeof(Arena));
    return layout && start == sizeof(MatchStart) && input == sizeof(TurnInput) && *turns >= 0 && *turns <= MATCH_MAX_TURNS;
}

bool match_load(Match *m, const char *text, MatchTurnFn each, void *ctx)
{
    static Arena kept;
    MatchStart start = {0};
    int turns = 0;
    unsigned hash = 0;
    match_restart(m, &m->start, 0);
    size_t bytes = 0;
    memset(&kept, 0, sizeof kept);
    if (!same_version(text, &turns, &hash, m, &bytes)) {
        return false;
    }
    const int back = m->rival_back;
    const int steps = m->steps;
    const char *at = strchr(text, '\n');
    at = at != NULL ? get_blob(at + 1, &start, sizeof start) : NULL;
    at = at != NULL ? get_blob(at, &kept, bytes) : NULL;
    if (at == NULL || start.scenario != NULL || start.setup.size <= 0 || start.setup.size > ARENA_MAX_W) {
        return false;
    }
    if (bytes != sizeof kept) {
        start.setup.classic = 1;
        start.setup.lesson = 0;
        if (bytes == offsetof(Arena, field)) start.setup.legacy = true;
    }
    /* The saved rules determine replay, including a v3 game saved again. */
    if (kept.field.enabled == 2 || kept.field.enabled == 3)
        start.setup.classic = (uint8_t)kept.field.enabled;
    match_restart(m, &start, 0);
    for (int i = 0; i <= turns && i < MATCH_MAX_TURNS; i++) {
        at = get_blob(at, &m->inputs[i], sizeof m->inputs[i]);
        if (at == NULL) {
            return false;
        }
        if (i == turns) {
            break;
        }
        match_replay_turn(m);
        if (each != NULL) {
            each(ctx, m);
        }
    }
    for (int c = 0; turns < MATCH_MAX_TURNS && c < COLONIES; c++) {
        run_pick(&m->arena, (Side)c, m->inputs[turns].pick[c]);
    }
    const bool same = arena_hash(&m->arena) == hash && arena_hash(&kept) == hash;
    m->arena = kept;
    m->rival_back = back;
    m->steps = steps;
    return same;
}
