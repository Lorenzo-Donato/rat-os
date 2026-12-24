#include "arena/match_save.h"

#include "arena/run.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/fields.h"
#include "arena/rivals.h"
#include <limits.h>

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
             b->run ? (b->six_kinds ? 1 : 2) : 0, (unsigned)b->luck, m->arena.field.enabled, b->lesson, m->arena.turn);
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

static bool legacy_load(Match *m, const char *text, MatchTurnFn each, void *ctx)
{
    static Arena kept;
    MatchStart start = {0};
    int turns = 0;
    unsigned hash = 0;
    memset(m, 0, sizeof *m);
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
    if (at == NULL || start.scenario != NULL || start.setup.size <= 0 || start.setup.size > ARENA_MAX_W ||
        (unsigned)start.setup.terrain >= TERRAIN_COUNT || (unsigned)start.setup.pace >= PACE_COUNT ||
        kept.unit_count < 0 || kept.unit_count > ARENA_MAX_UNITS || kept.building_count < 0 ||
        kept.building_count > ARENA_MAX_BUILDINGS || kept.turn != turns || kept.w < 1 || kept.w > ARENA_MAX_W ||
        kept.h < 1 || kept.h > ARENA_MAX_H || kept.find_count < 0 || kept.find_count > ARENA_MAX_FINDS ||
        kept.trap_count < 0 || kept.trap_count > ARENA_MAX_TRAPS) {
        return false;
    }
    if (bytes != sizeof kept) {
        start.setup.classic = 1;
        start.setup.lesson = 0;
        if (bytes == offsetof(Arena, field)) start.setup.legacy = true;
    }
    start.setup.six_kinds = start.setup.run; /* nine came after these saves */
    /* The saved rules determine replay, including a v3 game saved again. */
    if (kept.field.enabled >= 2 && kept.field.enabled <= 4)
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
    if (!same) return false;
    m->arena = kept;
    m->rival_back = back;
    m->steps = steps;
    return same;
}

/* A v5 save is a replay plus only the state that cannot be derived from
 * decisions. No addresses, enum storage, padding or native hash on disk. */
static uint32_t checksum(const char *p, size_t n)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ (unsigned char)p[i]) * 16777619u;
    return h;
}

/* Cross-check the reconstructed world without hashing native struct bytes. */
static void state_line(const Arena *a, char *line, size_t size)
{
    snprintf(line, size, "state %u %u %d %d %d %d %d %d %d\n",
             (unsigned)a->rng, (unsigned)a->luck, a->round, a->unit_count, a->building_count,
             a->colony[0].stored, a->colony[0].nest_hp, a->colony[1].stored, a->colony[1].nest_hp);
}

size_t match_save(const Match *m, char *out, size_t size)
{
    Text t = {out, size, 0};
    char row[120];
    put(&t, "match 5\n");
    size_t len = match_export(m, size > t.used ? out + t.used : NULL, size > t.used ? size - t.used : 0);
    if (!len) return 0;
    t.used += len;
    const TurnInput *pending = m->arena.turn < MATCH_MAX_TURNS ? &m->inputs[m->arena.turn] : NULL;
    snprintf(row, sizeof row, "resume %d %d %d %d\n", m->rival_back, m->steps,
             pending ? pending->pick[0] : 0, pending ? pending->pick[1] : 0);
    put(&t, row);
    state_line(&m->arena, row, sizeof row);
    put(&t, row);
    for (int i = 0; i < m->arena.unit_count; i++) {
        for (int j = 0; j < ARENA_MEMORY_MAX; j++) {
            int value = m->arena.units[i].memory[j];
            if (!value) continue;
            snprintf(row, sizeof row, "rat %d %d %d\n", i, j, value);
            put(&t, row);
        }
    }
    for (int i = 0; i < COLONIES; i++) {
        const Colony *c = &m->arena.colony[i];
        for (int j = 0; j < ARENA_SHARED_MAX; j++) {
            if (!c->shared[j] && !c->grabbed[j]) continue;
            snprintf(row, sizeof row, "board %d %d %d %d\n", i, j, (int)c->shared[j], c->grabbed[j]);
            put(&t, row);
        }
    }
    snprintf(row, sizeof row, "finish %08x\n", t.used < size ? (unsigned)checksum(out, t.used) : 0u);
    put(&t, row);
    return t.used;
}

/* Strict decimal fields. Parse the magnitude before narrowing, including
 * the full unsigned range of seeds and the negative limit of VM cells. */
static bool row(const char **pos, const char *tag, int *v, int count, unsigned unsigned_mask)
{
    const char *p = *pos;
    size_t len = strlen(tag);
    if (strncmp(p, tag, len)) return false;
    p += len;
    for (int i = 0; i < count; i++) {
        if (*p++ != ' ') return false;
        bool neg = *p == '-';
        bool wide = (unsigned_mask & (1u << i)) != 0;
        if (neg && wide) return false;
        if (neg) p++;
        if (*p < '0' || *p > '9') return false;
        int64_t n = 0;
        do {
            n = n * 10 + (*p++ - '0');
            if (n > UINT32_MAX) return false;
        } while (*p >= '0' && *p <= '9');
        if (neg) n = -n;
        if (wide && n > INT32_MAX) n -= INT64_C(4294967296);
        if (n < INT32_MIN || n > INT32_MAX) return false;
        v[i] = (int)n;
    }
    if (*p != '\n') return false;
    *pos = p + 1;
    return true;
}

static bool within(int x, int max)
{
    return x >= 0 && x <= max;
}

static bool read_start(const char **p, MatchStart *start, int *turns, int *rules)
{
    int v[12];
    const char tag[] = "RatOS-replay 1\nmap ";
    if (strncmp(*p, tag, sizeof tag - 1)) return false;
    *p += sizeof tag - 1;
    char id[64];
    size_t n = strcspn(*p, " \r\n");
    if (!n || n >= sizeof id) return false;
    memcpy(id, *p, n);
    id[n] = 0;
    *p += n;
    if (strcmp(id, "battle")) {
        int field = field_find(id);
        if (field < 0 || field >= field_count()) return false;
        start->scenario = field_at(field)->scenario;
    }
    if (!row(p, "", v, 11, (1u << 0) | (1u << 7)) ||
        !within(v[1], ARENA_MAX_W) || (!start->scenario && !v[1]) ||
        !within(v[2], TERRAIN_COUNT - 1) || !within(v[3], PACE_COUNT - 1) ||
        !within(v[4], 1) || !within(v[5], 1) || !within(v[6], 2) ||
        !within(v[8], 5) || !within(v[9], UINT8_MAX) || !within(v[10], MATCH_MAX_TURNS)) return false;
    BattleSetup *b = &start->setup;
    start->seed = (uint32_t)v[0];
    b->size = v[1];
    b->terrain = (Terrain)v[2];
    b->pace = (Pace)v[3];
    b->faults = v[4] != 0;
    b->legacy = v[5] != 0;
    b->run = v[6] != 0;
    b->six_kinds = v[6] == 1;
    b->luck = (uint32_t)v[7];
    *rules = v[8];
    b->classic = (uint8_t)(v[8] < 5 ? v[8] : 0);
    b->lesson = (uint8_t)v[9];
    *turns = v[10];
    if (!row(p, "players", v, 8, 0) || v[0] < -1 || v[0] >= rival_count() ||
        !within(v[1], rival_count())) return false;
    for (int i = 2; i < 8; i++) if (!within(v[i], 1000)) return false;
    start->rival = v[0];
    start->ally = v[1];
    start->slips = (RivalSlips){v[2], v[3], v[4], v[5], v[6], v[7]};
    for (int i = 0; i < COLONIES; i++) {
        if (!row(p, "start", v, 4, 0) || v[0] != i || !within(v[1], 1000000) ||
            !within(v[2], (1 << TECH_COUNT) - 1) || !within(v[3], 1)) return false;
        b->start[i] = (HeadStart){v[1], (unsigned)v[2], v[3] != 0};
    }
    return true;
}

static bool read_turn(const char **p, TurnInput *in, int k)
{
    int v[12];
    if (!row(p, "turn", v, 2, 0) || v[0] != k || !within(v[1], 1000)) return false;
    in->stumbled = v[1];
    for (int c = 0; c < COLONIES; c++) {
        if (!row(p, "order", v, 12, 0) || v[0] != c || !within(v[1], CARD_BYTES) ||
            !within(v[6], THRIFT_MUCH) || !within(v[9], 1) || !within(v[10], 1000000) ||
            !within(v[11], ARENA_SHARED_MAX)) return false;
        /* Orders may be refused in play, but tagged event IDs must fit in int. */
        if (v[3] == INT32_MIN || v[3] > INT32_MAX - ORDER_TECH ||
            v[5] > INT32_MAX - ORDER_SPELL || v[7] > INT32_MAX - ORDER_ITEM ||
            v[8] > INT32_MAX - ORDER_VOCATION) return false;
        in->pick[c] = (uint8_t)v[1];
        in->orders[c] = (ColonyOrder){v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9] != 0, v[10], v[11]};
    }
    int previous = -1;
    while (!strncmp(*p, "unit ", 5)) {
        if (!row(p, "unit", v, 9, 0) || v[0] <= previous || !within(v[0], ARENA_MAX_UNITS - 1) ||
            !within(v[1], ACT_REINFORCE) || !within(v[5], FAULT_EFFECTS) ||
            !within(v[6], UINT8_MAX) || !within(v[7], 1) || !within(v[8], UINT16_MAX)) return false;
        int i = previous = v[0];
        in->intents[i] = (Intent){(ActionKind)v[1], v[2], v[3], v[4]};
        in->faults[i] = (uint8_t)v[5];
        in->leaks[i] = (uint8_t)v[6];
        in->takes[i] = (uint8_t)v[7];
        in->steps[i] = (uint16_t)v[8];
    }
    return true;
}

static bool replay(Match *m, const char **p, MatchTurnFn each, void *ctx)
{
    MatchStart start = {0};
    int turns, rules, v[2];
    if (!read_start(p, &start, &turns, &rules)) return false;
    memset(m, 0, sizeof *m);
    match_restart(m, &start, 0);
    if (m->arena.field.enabled != rules || turns > m->arena.max_turns) return false;
    for (int k = 0; k < turns; k++) {
        if (m->arena.outcome != OUTCOME_RUNNING || !read_turn(p, &m->inputs[k], k)) return false;
        match_replay_turn(m);
        if (m->arena.turn != k + 1) return false;
        if (each) each(ctx, m);
    }
    return row(p, "result", v, 2, 0) && v[0] == (int)m->arena.outcome && v[1] == (int)m->arena.way;
}

bool match_import(Match *m, const char *text)
{
    return text && replay(m, &text, NULL, NULL) && !*text;
}

static bool read_memory(Match *m, const char **p)
{
    int v[4];
    int k = m->arena.turn;
    if (!row(p, "resume", v, 4, 0) || !within(v[0], MATCH_MAX_TURNS + 1000) ||
        v[1] != m->steps) return false;
    m->rival_back = v[0];
    for (int c = 0; c < COLONIES; c++) {
        int pick = v[c + 2];
        if (pick) {
            if (k == MATCH_MAX_TURNS || !run_pick(&m->arena, (Side)c, pick)) return false;
            m->inputs[k].pick[c] = (uint8_t)pick;
        }
    }
    char state[120];
    state_line(&m->arena, state, sizeof state);
    if (strncmp(*p, state, strlen(state))) return false;
    *p += strlen(state);
    /* Faults can write memory during replay. Omitted cells must be zero. */
    for (int i = 0; i < m->arena.unit_count; i++)
        memset(m->arena.units[i].memory, 0, sizeof m->arena.units[i].memory);
    for (int i = 0; i < COLONIES; i++) {
        Colony *c = &m->arena.colony[i];
        memset(c->shared, 0, sizeof c->shared);
        memset(c->grabbed, 0, sizeof c->grabbed);
        c->held = 0;
    }
    int prev = -1;
    while (!strncmp(*p, "rat ", 4)) {
        if (!row(p, "rat", v, 3, 0) || !within(v[0], m->arena.unit_count - 1) ||
            !within(v[1], ARENA_MEMORY_MAX - 1)) return false;
        int index = v[0] * ARENA_MEMORY_MAX + v[1];
        if (index <= prev) return false;
        prev = index;
        m->arena.units[v[0]].memory[v[1]] = v[2];
    }
    prev = -1;
    int end[COLONIES] = {0};
    while (!strncmp(*p, "board ", 6)) {
        if (!row(p, "board", v, 4, 0) || !within(v[0], COLONIES - 1) ||
            !within(v[1], ARENA_SHARED_MAX - 1) || !within(v[3], ARENA_SHARED_MAX - v[1])) return false;
        int index = v[0] * ARENA_SHARED_MAX + v[1];
        if (index <= prev) return false;
        prev = index;
        if (v[3]) {
            if (v[1] < ARENA_SHARED || v[1] < end[v[0]]) return false;
            m->arena.colony[v[0]].held += v[3];
            end[v[0]] = v[1] + v[3];
        }
        m->arena.colony[v[0]].shared[v[1]] = v[2];
        m->arena.colony[v[0]].grabbed[v[1]] = (uint16_t)v[3];
    }
    return true;
}

bool match_load(Match *m, const char *text, MatchTurnFn each, void *ctx)
{
    if (!text) return false;
    if (strncmp(text, "match 5\n", 8)) return legacy_load(m, text, each, ctx);
    const char *p = text + 8;
    const char *end = strstr(p, "\nfinish ");
    if (!end) return false;
    end++;
    char expected[32];
    snprintf(expected, sizeof expected, "finish %08x\n", (unsigned)checksum(text, (size_t)(end - text)));
    if (strncmp(end, expected, strlen(expected))) return false;
    const char *tail = end + strlen(expected);
    return (!*tail || !strncmp(tail, "waste ", 6)) && replay(m, &p, each, ctx) &&
           read_memory(m, &p) && p == end;
}
