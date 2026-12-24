#include "arena/match_old.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/run.h"

/* What the first line of the file says of the sizes. */
enum {
    START_BYTES = 96,
    INPUT_BYTES = 1432,
    ARENA_V1 = 55604,    /* ends before the ecology */
    ARENA_V2 = 57444,    /* ends before the genes */
    ARENA_V3 = 57464,
    ARENA_ROOM = ARENA_V3,
};

/* The limits of then. If one of today changes, reading has to say what
 * becomes of the difference. */
_Static_assert(ARENA_MAX_W == 64 && ARENA_MAX_H == 64 && ARENA_MAX_UNITS == 64 && ARENA_MAX_BUILDINGS == 64 &&
               ARENA_SHARED_MAX == 1024 && ARENA_MEMORY_MAX == 24 && ARENA_MAX_FINDS == 48 && ARENA_MAX_TRAPS == 64 &&
               ARENA_MAX_SPAWNS == 4 && COLONIES == 2 && MAT_COUNT == 4 && ITEM_COUNT == 9 && QUALITIES == 4 &&
               TECH_COUNT == 4 && SPELL_COUNT == 6 && BUG_COUNT == 7 && TASK_MARKS == 6 && RUN_CARDS == 3 && RUN_ROUNDS == 5,
               "the layout of the old saves");

/* --- bytes -------------------------------------------------------------------- */

typedef struct {
    const uint8_t *data;
    size_t size, at;
    bool ok;
} Wire;

static uint32_t number(Wire *w, size_t size)
{
    w->at = (w->at + size - 1) / size * size; /* each kind of number at a multiple of its size */
    if (w->at + size > w->size) {
        w->ok = false;
        return 0;
    }
    uint32_t n = 0;
    for (size_t i = 0; i < size; i++) {
        n |= (uint32_t)w->data[w->at + i] << (8 * i);
    }
    w->at += size;
    return n;
}

static uint32_t u32(Wire *w)
{
    return number(w, 4);
}

static int i32(Wire *w)
{
    const uint32_t n = number(w, 4);
    return n <= INT32_MAX ? (int)n : -(int)(UINT32_MAX - n) - 1;
}

static uint16_t u16(Wire *w)
{
    return (uint16_t)number(w, 2);
}

static uint8_t u8(Wire *w)
{
    return (uint8_t)number(w, 1);
}

static int8_t i8(Wire *w)
{
    const int n = u8(w);
    return (int8_t)(n > INT8_MAX ? n - 256 : n);
}

static bool flag(Wire *w)
{
    const uint8_t n = u8(w);
    w->ok = w->ok && n <= 1;
    return n != 0;
}

static void ints(Wire *w, int *out, int n)
{
    for (int i = 0; i < n; i++) {
        out[i] = i32(w);
    }
}

static void flags(Wire *w, bool *out, int n)
{
    for (int i = 0; i < n; i++) {
        out[i] = flag(w);
    }
}

static void bytes(Wire *w, uint8_t *out, int n)
{
    for (int i = 0; i < n; i++) {
        out[i] = u8(w);
    }
}

/* A struct ends at a multiple of its largest number: 4, for all of these. */
static void end(Wire *w)
{
    w->at = (w->at + 3) / 4 * 4;
}

/* --- how it began, and each turn ------------------------------------------------- */

static bool read_start(Wire *w, MatchStart *s)
{
    BattleSetup *b = &s->setup;
    if (u32(w) != 0 || u32(w) != 0) { /* a pointer: there is none in a battle */
        return false;
    }
    b->size = i32(w);
    b->terrain = (Terrain)i32(w);
    b->faults = flag(w);
    b->legacy = flag(w);
    b->classic = u8(w);
    b->lesson = u8(w);
    b->pace = (Pace)i32(w);
    for (int c = 0; c < COLONIES; c++) {
        b->start[c].bytes = i32(w);
        b->start[c].techs = u32(w);
        b->start[c].forecast = flag(w);
        end(w);
    }
    b->run = flag(w);
    b->luck = u32(w);
    s->seed = u32(w);
    s->slips.wrong = i32(w);
    s->slips.broken = i32(w);
    s->slips.turns = i32(w);
    s->slips.reaction = i32(w);
    s->slips.lost = i32(w);
    s->slips.writing = i32(w);
    s->rival = i32(w);
    s->ally = i32(w);
    return w->ok;
}

static bool read_input(Wire *w, TurnInput *in)
{
    for (int i = 0; i < ARENA_MAX_UNITS; i++) {
        Intent *a = &in->intents[i];
        a->kind = (ActionKind)i32(w);
        a->dir = i32(w);
        a->line = i32(w);
        a->what = i32(w);
    }
    for (int c = 0; c < COLONIES; c++) {
        ColonyOrder *o = &in->orders[c];
        o->recruit = i32(w);
        o->research = i32(w);
        o->line = i32(w);
        o->cast = i32(w);
        o->thrift = i32(w);
        o->craft = i32(w);
        o->adopt = i32(w);
        o->sorted = flag(w);
        o->sort_steps = i32(w);
        o->held = i32(w);
    }
    in->stumbled = i32(w);
    bytes(w, in->faults, ARENA_MAX_UNITS);
    bytes(w, in->leaks, ARENA_MAX_UNITS);
    bytes(w, in->takes, ARENA_MAX_UNITS);
    for (int i = 0; i < ARENA_MAX_UNITS; i++) {
        in->steps[i] = u16(w);
    }
    bytes(w, in->pick, COLONIES);
    end(w);
    return w->ok && w->at == w->size;
}

/* --- the world --------------------------------------------------------------------- */

static void read_run(Wire *w, RunSide *r)
{
    r->modules = u32(w);
    ints(w, r->offer, RUN_CARDS);
    r->seals = i32(w);
    ints(w, r->lit, TASK_MARKS);
    r->solved = i32(w);
    r->slips = i32(w);
    r->rounds = u32(w);
    ints(w, r->took, RUN_ROUNDS);
}

static void read_stats(Wire *w, ColonyStats *s)
{
    s->gathered = i32(w);
    s->produced = i32(w);
    s->spent = i32(w);
    s->walked = i32(w);
    s->refused = i32(w);
    s->blocked = i32(w);
    s->lost = i32(w);
    s->beaten = i32(w);
    s->steps = i32(w);
    ints(w, s->hauled, MAT_COUNT);
    s->crafted = i32(w);
    s->fine = i32(w);
    s->mastered = u32(w);
    s->faults = i32(w);
    s->overheated = i32(w);
    s->casts = i32(w);
    s->repertoire = u32(w);
}

static void read_colony(Wire *w, Colony *c)
{
    c->playing = flag(w);
    c->nest_x = i32(w);
    c->nest_y = i32(w);
    c->nest_hp = i32(w);
    c->stored = i32(w);
    ints(w, c->goods, GOODS);
    for (int i = 0; i < ITEM_COUNT; i++) {
        ints(w, c->items[i], QUALITIES);
    }
    c->job.item = (Item)i32(w);
    c->job.work = i32(w);
    c->job.level = i32(w);
    c->job.quality = i32(w);
    c->job.fresh = flag(w);
    c->job.seed = u32(w);
    c->vocation = (Vocation)i32(w);
    c->held = i32(w);
    for (int i = 0; i < ARENA_SHARED_MAX; i++) {
        c->grabbed[i] = u16(w);
    }
    c->monument = i32(w);
    c->reaction = i32(w);
    for (int y = 0; y < ARENA_MAX_H; y++) {
        for (int x = 0; x < ARENA_MAX_W; x++) {
            c->seen[y][x] = i8(w);
        }
    }
    for (int y = 0; y < ARENA_MAX_H; y++) {
        flags(w, c->visible[y], ARENA_MAX_W);
    }
    flags(w, c->tech, TECH_COUNT);
    c->born = i32(w);
    c->debt = i32(w);
    for (int i = 0; i < ARENA_SHARED_MAX; i++) {
        c->shared[i] = i32(w);
    }
    c->charge = i32(w);
    c->spell = (Spell)i32(w);
    c->spell_left = i32(w);
    ints(w, c->casts, SPELL_COUNT);
    read_run(w, &c->run);
    read_stats(w, &c->stats);
}

static void read_unit(Wire *w, Unit *u)
{
    u->id = i32(w);
    u->side = (Side)i32(w);
    u->kind = (Kind)i32(w);
    u->alive = flag(w);
    u->x = i32(w);
    u->y = i32(w);
    u->hp = i32(w);
    u->max_hp = i32(w);
    u->cargo = i32(w);
    u->cargo_max = i32(w);
    u->load = (Matter)i32(w);
    u->breath = i32(w);
    u->item = (Item)i32(w);
    u->quality = i32(w);
    u->attack = i32(w);
    for (int i = 0; i < ARENA_MEMORY_MAX; i++) {
        u->memory[i] = i32(w);
    }
    flags(w, u->seen, COLONIES);
    u->pilot = i32(w);
    u->stunned = i32(w);
    u->thought = i32(w);
    u->heat = i32(w);
    u->jammed = i32(w);
    u->gathered = i32(w);
    u->delivered = i32(w);
    u->invalid = i32(w);
    u->blocked = i32(w);
    u->damage_taken = i32(w);
}

static void read_building(Wire *w, Building *b)
{
    b->kind = (Kind)i32(w);
    b->side = (Side)i32(w);
    b->x = i32(w);
    b->y = i32(w);
    b->hp = i32(w);
    b->level = i32(w);
    b->work = i32(w);
}

/* What lies on the ground, hidden or not. */
static void read_ground(Wire *w, Arena *a)
{
    for (int i = 0; i < ARENA_MAX_FINDS; i++) {
        Find *f = &a->finds[i];
        f->item = (Item)i32(w);
        f->quality = i32(w);
        f->x = i32(w);
        f->y = i32(w);
        f->gone = flag(w);
        flags(w, f->known, COLONIES);
        end(w);
    }
    a->find_count = i32(w);
    a->find_luck = u32(w);
    for (int i = 0; i < ARENA_MAX_TRAPS; i++) {
        Trap *t = &a->traps[i];
        t->kind = (TrapKind)i32(w);
        t->x = i32(w);
        t->y = i32(w);
        t->owner = i32(w);
        t->uses = i32(w);
        t->fade = i32(w);
        t->rotted = u32(w);
        t->gone = flag(w);
        flags(w, t->known, COLONIES);
        end(w);
    }
    a->trap_count = i32(w);
    a->trap_luck = u32(w);
}

static void read_task(Wire *w, Task *t)
{
    t->kind = (TaskKind)i32(w);
    t->want = (Want)i32(w);
    t->first = (First)i32(w);
    t->every = i32(w);
    t->rest = i32(w);
    t->across = i32(w);
    t->down = i32(w);
    t->goods = i32(w);
    t->marks = i32(w);
    ints(w, t->x, TASK_MARKS);
    ints(w, t->y, TASK_MARKS);
    ints(w, t->value, TASK_MARKS);
    t->prize = i32(w);
    t->begins = i32(w);
    t->ends = i32(w);
}

static void read_ecology(Wire *w, Frontier *f)
{
    f->enabled = i32(w);
    f->mutations = i32(w);
    for (int i = 0; i < ARENA_MAX_SPAWNS; i++) {
        Hive *h = &f->hive[i];
        h->biomass = i32(w);
        h->level = i32(w);
        h->pressure = i32(w);
        h->rally_x = i32(w);
        h->rally_y = i32(w);
        h->rally_until = i32(w);
        h->last_spawn = i32(w);
    }
    for (int i = 0; i < ARENA_MAX_UNITS; i++) {
        Insect *b = &f->bug[i];
        b->species = i32(w);
        b->hive = i32(w);
        b->rank = i32(w);
        b->born = i32(w);
        b->last_trap = i32(w);
    }
    ints(w, f->expires, ARENA_MAX_TRAPS);
    for (int c = 0; c < COLONIES; c++) {
        FieldStats *s = &f->side[c];
        ints(w, s->components, BUG_COUNT);
        s->studied = i32(w);
        s->reinforced = i32(w);
        s->lure_until = i32(w);
        s->last_trap = i32(w);
        s->sectors = i32(w);
        s->holding = i32(w);
        s->prosperous = i32(w);
        s->active = i32(w);
        s->worn = i32(w);
        s->damage = i32(w);
        s->placed = i32(w);
        s->disarmed = i32(w);
        s->caught = i32(w);
        s->reclaims = i32(w);
        s->hybrids = i32(w);
        s->failures = i32(w);
    }
}

/* The match itself: turns, goal, events, rounds. */
static void read_course(Wire *w, Arena *a)
{
    a->defeated = i32(w);
    a->eaten = i32(w);
    flags(w, a->forecast, COLONIES);
    a->round = i32(w);
    a->round_every = i32(w);
    a->before = (RoundKind)i32(w);
    a->now = (RoundKind)i32(w);
    a->next = (RoundKind)i32(w);
    a->on_sale = (Kind)i32(w);
    a->crumbs = i32(w);
    a->seed = u32(w);
    a->rng = u32(w);
    a->run = flag(w);
    a->luck = u32(w);
    a->deck = u32(w);
    read_task(w, &a->task);
    a->outcome = (Outcome)i32(w);
    a->way = (Way)i32(w);
}

static bool read_arena(Wire *w, Arena *a)
{
    a->w = i32(w);
    a->h = i32(w);
    for (int y = 0; y < ARENA_MAX_H; y++) {
        for (int x = 0; x < ARENA_MAX_W; x++) {
            a->tile[y][x] = i8(w);
        }
    }
    for (int y = 0; y < ARENA_MAX_H; y++) {
        bytes(w, a->amount[y], ARENA_MAX_W);
    }
    for (int c = 0; c < COLONIES; c++) {
        read_colony(w, &a->colony[c]);
    }
    for (int i = 0; i < ARENA_MAX_BUILDINGS; i++) {
        read_building(w, &a->buildings[i]);
    }
    a->building_count = i32(w);
    a->faults = flag(w);
    for (int i = 0; i < ARENA_MAX_UNITS; i++) {
        read_unit(w, &a->units[i]);
    }
    a->unit_count = i32(w);
    a->next_id = i32(w);
    ints(w, a->spawn_x, ARENA_MAX_SPAWNS);
    ints(w, a->spawn_y, ARENA_MAX_SPAWNS);
    a->spawn_count = i32(w);
    a->bug_first_turn = i32(w);
    a->bug_every = i32(w);
    a->bug_max = i32(w);
    a->turn = i32(w);
    a->max_turns = i32(w);
    a->goal_kind = (GoalKind)i32(w);
    a->goal = i32(w);
    a->target_x = i32(w);
    a->target_y = i32(w);
    read_ground(w, a);
    read_course(w, a);
    if (w->size >= ARENA_V2) {
        read_ecology(w, &a->field);
    }
    if (w->size >= ARENA_V3) {
        for (int i = 0; i < ARENA_MAX_SPAWNS; i++) {
            a->evolution.genes[i] = u32(w);
        }
        a->evolution.lesson = i32(w);
    }
    return w->ok && w->at == w->size;
}

/* --- the file --------------------------------------------------------------------- */

static int digit(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/* One line into bytes: two digits each, and "z12_" for a run of zeros.
 * Where the next line begins, or NULL if it does not fit. */
static const char *get_line(const char *s, uint8_t *out, size_t size)
{
    size_t n = 0;
    while (*s != '\n') {
        if (*s == 'z') {
            char *stop;
            const unsigned long zeros = strtoul(s + 1, &stop, 16);
            if (*stop != '_' || zeros > size - n) {
                return NULL;
            }
            memset(out + n, 0, zeros);
            n += zeros;
            s = stop + 1;
        } else {
            const int high = digit(s[0]);
            const int low = high >= 0 ? digit(s[1]) : -1;
            if (low < 0 || n >= size) {
                return NULL;
            }
            out[n++] = (uint8_t)(high * 16 + low);
            s += 2;
        }
    }
    return n == size ? s + 1 : NULL;
}

typedef struct {
    int turns, rival_back, steps;
    size_t arena;
    unsigned hash;
} Header;

static bool read_header(const char *text, Header *h)
{
    static const size_t arena[] = {0, ARENA_V1, ARENA_V2, ARENA_V3, ARENA_V3};
    int version = 0;
    unsigned long start = 0;
    unsigned long input = 0;
    unsigned long world = 0;
    if (sscanf(text, "match %d %lu %lu %lu %d %x %d %d", &version, &start, &input, &world, &h->turns, &h->hash,
               &h->rival_back, &h->steps) != 8 || version < 1 || version > 4) {
        return false;
    }
    h->arena = arena[version];
    return start == START_BYTES && input == INPUT_BYTES && world == h->arena && h->turns >= 0 && h->turns <= MATCH_MAX_TURNS;
}

static bool sound(const MatchStart *start, const Arena *a, int turns)
{
    return start->setup.size > 0 && start->setup.size <= ARENA_MAX_W &&
           (unsigned)start->setup.terrain < TERRAIN_COUNT && (unsigned)start->setup.pace < PACE_COUNT &&
           a->unit_count >= 0 && a->unit_count <= ARENA_MAX_UNITS && a->building_count >= 0 &&
           a->building_count <= ARENA_MAX_BUILDINGS && a->turn == turns && a->w >= 1 && a->w <= ARENA_MAX_W &&
           a->h >= 1 && a->h <= ARENA_MAX_H && a->find_count >= 0 && a->find_count <= ARENA_MAX_FINDS &&
           a->trap_count >= 0 && a->trap_count <= ARENA_MAX_TRAPS;
}

/* The rules of the version that wrote it. */
static void old_rules(const Header *h, const Arena *kept, MatchStart *start)
{
    start->setup.six_kinds = start->setup.run; /* nine came after these saves */
    if (h->arena != ARENA_V3) {
        start->setup.classic = 1;
        start->setup.lesson = 0;
        start->setup.legacy = start->setup.legacy || h->arena == ARENA_V1;
    }
    /* the saved ones, including those of a v3 game saved again */
    if (kept->field.enabled >= 2 && kept->field.enabled <= 4) {
        start->setup.classic = (uint8_t)kept->field.enabled;
    }
}

/* Plays the turns again, one line each. */
static bool replay(Match *m, const char *at, int turns, MatchTurnFn each, void *ctx)
{
    uint8_t raw[INPUT_BYTES];
    for (int i = 0; i <= turns && i < MATCH_MAX_TURNS; i++) {
        at = get_line(at, raw, sizeof raw);
        if (at == NULL || !read_input(&(Wire){raw, sizeof raw, 0, true}, &m->inputs[i])) {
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
    return true;
}

bool match_load_old(Match *m, const char *text, MatchTurnFn each, void *ctx)
{
    static Arena kept; /* large */
    static uint8_t raw[ARENA_ROOM];
    MatchStart start = {0};
    Header h;
    if (!read_header(text, &h)) {
        return false;
    }
    const char *at = strchr(text, '\n');
    at = at != NULL ? get_line(at + 1, raw, START_BYTES) : NULL;
    if (at == NULL || !read_start(&(Wire){raw, START_BYTES, 0, true}, &start)) {
        return false;
    }
    memset(&kept, 0, sizeof kept);
    at = get_line(at, raw, h.arena);
    if (at == NULL || !read_arena(&(Wire){raw, h.arena, 0, true}, &kept) || !sound(&start, &kept, h.turns)) {
        return false;
    }
    old_rules(&h, &kept, &start);
    memset(m, 0, sizeof *m);
    match_restart(m, &start, 0);
    if (!replay(m, at, h.turns, each, ctx) || arena_hash(&m->arena) != h.hash || arena_hash(&kept) != h.hash) {
        return false;
    }
    m->arena = kept; /* with what the programs remembered, which no turn tells */
    m->rival_back = h.rival_back;
    m->steps = h.steps;
    return true;
}
