#include "battle/bench.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/rivals.h"
#include "arena/run.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "progress/project.h"

MatchStart battle_start(const Battles *b, uint32_t seed)
{
    /* a sector of the conquest is always the same map */
    MatchStart start = {.setup = b->setup, .seed = b->conquest ? b->seed : seed};
    if (b->foe.by == BY_RIVAL) {
        start.slips = level_rules(level_now())->slips;
        start.rival = b->foe.index;
        start.ally = b->setup.run && b->ally.by != BY_NOBODY ? b->ally.index + 1 : 0;
        level_setup(level_now(), &start.setup);
    } else { /* code against code: nothing but the code decides */
        start.setup.start[SIDE_COLONY].forecast = level_rules(level_now())->forecast;
    }
    return start;
}

/* --- what to compare with ---------------------------------------------------------- */

void bench_other_name(Commander c, char *out, size_t size)
{
    if (c.by == BY_NOBODY) {
        snprintf(out, size, "%s", tr(S_BN_FIRST));
    } else {
        commander_name(c, out, size);
    }
}

Commander bench_next_other(Commander c, int dir)
{
    do {
        c = commander_next(c, dir, true);
    } while (c.by != BY_NOBODY && c.by != BY_CHAMPION && c.by != BY_VERSION);
    return c;
}

static bool build_other(Commander c, BotProgram *out)
{
    if (c.by != BY_NOBODY) {
        return commander_build(c, out);
    }
    Worktree wt;
    wt_init(&wt);
    battle_starter_project(&wt);
    const bool ok = bot_build(out, &wt);
    wt_free(&wt);
    return ok;
}

/* --- playing ------------------------------------------------------------------------- */

uint32_t bench_seed(const Bench *b, int map)
{
    const uint32_t seed = b->battle.seed + (uint32_t)map;
    return seed != 0 ? seed : 1;
}

/* Both runs meet the rival, the ally and the slips of the last one: only
 * the cards and the tasks are each one's own. */
static MatchStart start_of(const Bench *b, BenchSide side, uint32_t seed)
{
    if (!b->scripted) {
        return battle_start(&b->battle, seed);
    }
    MatchStart start = run_script_start(&b->script[BENCH_NOW], seed);
    const BattleSetup own = run_script_start(&b->script[side], seed).setup;
    start.setup.luck = own.luck;
    start.setup.six_kinds = own.six_kinds;
    return start;
}

static void next_game(Bench *b)
{
    if (b->now < b->maps * BENCH_SIDES) {
        const BenchSide side = (BenchSide)(b->now % BENCH_SIDES);
        const MatchStart start = start_of(b, side, bench_seed(b, b->now / BENCH_SIDES));
        match_restart(b->match, &start, 0);
        memset(b->foe.last, 0, sizeof b->foe.last); /* nobody brings anything from the game before */
        memset(b->ally.last, 0, sizeof b->ally.last);
        memset(b->bot[side].last, 0, sizeof b->bot[0].last);
        run_script_rewind(&b->script[side]);
        b->rat_turns = 0;
    } else {
        free(b->match);
        b->match = NULL;
    }
}

static int maps_of(int asked)
{
    return asked < 1 ? 1 : asked > BENCH_MOST ? BENCH_MOST : asked;
}

/* The others of the battle, and the first game. */
static bool begin(Bench *b)
{
    const bool others = commander_build(b->battle.foe, &b->foe) && (b->battle.ally.by == BY_NOBODY || commander_build(b->battle.ally, &b->ally));
    b->match = others ? calloc(1, sizeof *b->match) : NULL;
    if (b->match != NULL) {
        next_game(b);
    }
    return b->match != NULL;
}

bool bench_start_run(Bench *b, RunOther against, int maps)
{
    bench_free(b);
    for (int i = 0; i < BENCH_SIDES; i++) {
        run_script_init(&b->script[i]);
    }
    b->scripted = true;
    b->against = against;
    b->maps = maps_of(maps);
    RunScript *last = &b->script[BENCH_NOW];
    RunScript *other = &b->script[BENCH_OTHER];
    b->broken[BENCH_NOW] = !run_script_load(last, SCRIPT_LAST);
    /* its rounds have the turns of its size */
    b->broken[BENCH_OTHER] = !run_script_load(other, against == RUN_BEFORE ? SCRIPT_BEFORE : SCRIPT_LAST) || other->start.setup.size != last->start.setup.size;
    if (b->broken[BENCH_NOW] || b->broken[BENCH_OTHER]) {
        return false;
    }
    b->battle = (Battles){.setup = last->start.setup, .seed = last->start.seed, .foe = {BY_RIVAL, last->start.rival},
                          .ally = last->start.ally > 0 ? (Commander){BY_RIVAL, last->start.ally - 1} : (Commander){BY_NOBODY, 0}};
    return begin(b);
}

bool bench_start(Bench *b, const Battles *battle, const Worktree *project, Commander other, int maps)
{
    bench_free(b);
    b->battle = *battle;
    b->other = other;
    b->maps = maps_of(maps);
    b->broken[BENCH_NOW] = !bot_build(&b->bot[BENCH_NOW], project);
    b->broken[BENCH_OTHER] = !build_other(other, &b->bot[BENCH_OTHER]);
    return !b->broken[BENCH_NOW] && !b->broken[BENCH_OTHER] && begin(b);
}

void bench_free(Bench *b)
{
    free(b->match);
    for (int i = 0; i < BENCH_SIDES; i++) {
        bot_free(&b->bot[i]);
        run_script_free(&b->script[i]);
    }
    bot_free(&b->foe);
    bot_free(&b->ally);
    memset(b, 0, sizeof *b);
}

static int ahead(const BenchGame *g)
{
    return g->mine - g->theirs;
}

static int lead_of(const Arena *a)
{
    return arena_score(a, SIDE_COLONY) - arena_score(a, SIDE_RIVAL);
}

static void write_result(BenchGame *g, const Arena *a, long long rat_turns)
{
    const ColonyStats *s = &a->colony[SIDE_COLONY].stats;
    g->played = true;
    g->outcome = a->outcome;
    g->mine = arena_score(a, SIDE_COLONY);
    g->theirs = arena_score(a, SIDE_RIVAL);
    g->turns = a->turn;
    g->cost = battle_cost(s);
    const FieldStats *f = &a->field.side[SIDE_COLONY];
    g->traps = f->placed;
    g->disarmed = f->disarmed;
    g->hybrids = f->hybrids;
    g->reclaimed = f->reclaims;
    g->active = rat_turns;
    g->steps = s->steps;
    g->worn = a->field.side[SIDE_COLONY].worn;
    g->wasted = rat_turns > 0 ? (int)(100LL * a->field.side[SIDE_COLONY].failures / rat_turns) : 0;
    g->fallen = s->lost;
    g->faults = s->faults;
    for (int t = a->turn + 1; t <= MATCH_MAX_TURNS; t++) { /* over: it stays as it ended */
        g->lead[t] = (int16_t)ahead(g);
    }
}

/* Who decides for the colony in the turn about to be played. */
static BotProgram *player(Bench *b)
{
    const int side = b->now % BENCH_SIDES;
    Match *m = b->match;
    BotProgram *bot = &b->bot[side];
    if (b->scripted) {
        run_script_turn(&b->script[side], m, side == BENCH_OTHER && b->against == RUN_ONCE, &bot);
    } else if (run_offered(&m->arena, SIDE_COLONY)) {
        /* The cards are taken between rounds: the bench has no one to
         * choose, so it takes the first offered, the same for both. */
        m->inputs[m->arena.turn].pick[SIDE_COLONY] = 1;
    }
    return bot;
}

bool bench_step(Bench *b, int turns)
{
    for (int i = 0; i < turns && b->match != NULL; i++) {
        const Arena *a = &b->match->arena;
        BenchGame *g = &b->at[b->now / BENCH_SIDES][b->now % BENCH_SIDES];
        b->rat_turns += arena_colony_alive(a);
        match_play_turn(b->match, &(Programs){player(b), b->battle.ally.by != BY_NOBODY ? &b->ally : NULL, &b->foe});
        for (int j = 0; j < b->match->log.count; j++) {
            const ArenaEvent *ev = &b->match->log.events[j];
            if (ev->side != SIDE_COLONY || ev->other <= 0 || ev->other >= BUG_COUNT) continue;
            if (ev->kind == EV_SPECIES) g->sightings[ev->other]++;
            if (ev->kind == EV_COMPONENT) g->components[ev->other]++;
        }
        if (a->turn <= MATCH_MAX_TURNS) {
            g->lead[a->turn] = (int16_t)lead_of(a);
        }
        if (a->outcome != OUTCOME_RUNNING) {
            write_result(g, a, b->rat_turns);
            b->now++;
            next_game(b);
        }
    }
    return b->match != NULL;
}

/* --- what came out ---------------------------------------------------------------------- */

int bench_pairs(const Bench *b)
{
    return b->now / BENCH_SIDES;
}

static int by_size(const void *a, const void *b)
{
    const int x = *(const int *)a;
    const int y = *(const int *)b;
    return (x > y) - (x < y);
}

BenchSum bench_sum(const Bench *b, BenchSide side)
{
    BenchSum s = {.games = bench_pairs(b), .cost = COST_NA};
    int leads[BENCH_MOST];
    long long total = 0;
    long long cost = 0;
    if (s.games == 0) {
        return s;
    }
    for (int i = 0; i < s.games; i++) {
        const BenchGame *g = &b->at[i][side];
        leads[i] = ahead(g);
        total += leads[i];
        if (g->cost >= 0) {
            cost += g->cost;
            s.samples++;
        }
        s.wasted += g->wasted;
        s.wins += g->outcome == OUTCOME_WON;
        for (int k = 1; k < BUG_COUNT; k++) {
            s.sightings[k] += g->sightings[k];
            s.components[k] += g->components[k];
        }
        s.traps += g->traps;
        s.disarmed += g->disarmed;
        s.hybrids += g->hybrids;
        s.reclaimed += g->reclaimed;
        s.active += g->active;
        s.steps += g->steps;
        s.worn += g->worn;
        s.fallen += g->fallen;
        s.faults += g->faults;
    }
    qsort(leads, (size_t)s.games, sizeof leads[0], by_size);
    s.mean = (int)(total / s.games);
    s.middle = (leads[(s.games - 1) / 2] + leads[s.games / 2]) / 2;
    s.worst = leads[0];
    s.best = leads[s.games - 1];
    if (s.samples > 0) s.cost = (int)(cost / s.samples);
    s.wasted /= s.games;
    return s;
}

/* The sign test: if neither were better, each map would be the toss of a
 * coin. Out of a hundred such comparisons, how many would lean at least
 * this much, to one side or the other, rounded up. Ties tell nothing. */
static int luck_of(int more, int tosses)
{
    double ways = 1.0; /* tosses choose k, over 2 to the tosses */
    double tail = 0.0;
    for (int i = 0; i < tosses; i++) {
        ways /= 2.0;
    }
    for (int k = 0; k <= tosses; k++) {
        tail += k >= more ? ways : 0.0;
        ways = ways * (tosses - k) / (k + 1);
    }
    const double both = tail * 200.0;
    const int whole = (int)both;
    return both >= 100.0 ? 100 : both > whole ? whole + 1 : whole;
}

BenchDuel bench_duel(const Bench *b)
{
    BenchDuel d = {0, 0, 0, 100};
    for (int i = 0; i < bench_pairs(b); i++) {
        const int gap = ahead(&b->at[i][BENCH_NOW]) - ahead(&b->at[i][BENCH_OTHER]);
        d.now += gap > 0;
        d.other += gap < 0;
        d.same += gap == 0;
    }
    if (d.now + d.other > 0) {
        d.luck = luck_of(d.now > d.other ? d.now : d.other, d.now + d.other);
    }
    return d;
}

int bench_parting(const Bench *b, int map)
{
    const BenchGame *x = &b->at[map][BENCH_NOW];
    const BenchGame *y = &b->at[map][BENCH_OTHER];
    const int last = x->turns > y->turns ? x->turns : y->turns;
    for (int t = 1; t <= last; t++) {
        if (x->lead[t] != y->lead[t]) {
            return t;
        }
    }
    return 0;
}
