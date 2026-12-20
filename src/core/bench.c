#include "core/bench.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/rivals.h"
#include "arena/run.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "core/project.h"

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

static void next_game(Bench *b)
{
    if (b->now < b->maps * BENCH_SIDES) {
        const MatchStart start = battle_start(&b->battle, bench_seed(b, b->now / BENCH_SIDES));
        match_restart(b->match, &start, 0);
        memset(b->foe.last, 0, sizeof b->foe.last); /* nobody brings anything from the game before */
        memset(b->ally.last, 0, sizeof b->ally.last);
        memset(b->bot[b->now % BENCH_SIDES].last, 0, sizeof b->bot[0].last);
        b->rat_turns = 0;
    } else {
        free(b->match);
        b->match = NULL;
    }
}

bool bench_start(Bench *b, const Battles *battle, const Worktree *project, Commander other, int maps)
{
    bench_free(b);
    b->battle = *battle;
    b->other = other;
    b->maps = maps < 1 ? 1 : maps > BENCH_MOST ? BENCH_MOST : maps;
    b->broken[BENCH_NOW] = !bot_build(&b->bot[BENCH_NOW], project);
    b->broken[BENCH_OTHER] = !build_other(other, &b->bot[BENCH_OTHER]);
    const bool others = commander_build(battle->foe, &b->foe) && (battle->ally.by == BY_NOBODY || commander_build(battle->ally, &b->ally));
    b->match = calloc(1, sizeof *b->match);
    if (b->match == NULL || !others || b->broken[BENCH_NOW] || b->broken[BENCH_OTHER]) {
        free(b->match);
        b->match = NULL;
        return false;
    }
    next_game(b);
    return true;
}

void bench_free(Bench *b)
{
    free(b->match);
    for (int i = 0; i < BENCH_SIDES; i++) {
        bot_free(&b->bot[i]);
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

bool bench_step(Bench *b, int turns)
{
    for (int i = 0; i < turns && b->match != NULL; i++) {
        const Arena *a = &b->match->arena;
        BenchGame *g = &b->at[b->now / BENCH_SIDES][b->now % BENCH_SIDES];
        b->rat_turns += arena_colony_alive(a);
        /* In a run the cards are taken between rounds: the bench has no
         * one to choose, so it takes the first offered, the same for both
         * programs being compared. */
        if (run_offered(a, SIDE_COLONY)) {
            b->match->inputs[a->turn].pick[SIDE_COLONY] = 1;
        }
        match_play_turn(b->match, &(Programs){&b->bot[b->now % BENCH_SIDES], b->battle.ally.by != BY_NOBODY ? &b->ally : NULL, &b->foe});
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
