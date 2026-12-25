#include "test.h"

#include <string.h>

#include "arena/ledger.h"
#include "arena/match.h"
#include "arena/rules.h"
#include "arena/run_code.h"
#include "battle/difficulty.h"

/* The books of the colony: they agree with the rules turn by turn, and
 * come out the same when made again from the inputs. */

static Match match; /* large */
static BotProgram bot;
static BotProgram foe;
static Ledger ledger;
static Ledger again;

static void begin(uint32_t seed)
{
    const MatchStart s = {.setup = {.size = 12, .terrain = TERRAIN_PLAIN, .run = true, .luck = seed}, .seed = seed,
                          .slips = level_rules(LEVEL_INTERMEDIATE)->slips, .rival = 1};
    Worktree wt;
    bot_free(&foe);
    match_restart(&match, &s, 0);
    ledger_start(&ledger, &match.arena);
    wt_init(&wt);
    run_starter_project(&wt);
    bot_free(&bot);
    CHECK(bot_build(&bot, &wt));
    wt_free(&wt);
}

static void play_until(int turn)
{
    const Programs programs = {.colony = &bot, .rival = &foe};
    while (match.arena.turn < turn && match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &programs);
        ledger_note(&ledger, &match);
    }
}

static void check_books(void)
{
    const Arena *a = &match.arena;
    const ColonyStats *st = &a->colony[SIDE_COLONY].stats;
    const LedgerTurn *now = &ledger.at[ledger.last];
    int delivered = 0;
    int alive = 0;
    CHECK(ledger.last == a->turn);
    CHECK(now->stored == a->colony[SIDE_COLONY].stored && now->rats == arena_colony_alive(a));
    CHECK(now->produced == st->produced && now->spent == st->spent);
    CHECK(now->steps == match.steps);
    /* what rats hauled and works made is all in what came in, turn by turn */
    for (int t = 1; t <= ledger.last; t++) {
        const LedgerTurn *was = &ledger.at[t - 1];
        const int known = ledger.at[t].hauled - was->hauled + ledger.at[t].produced - was->produced;
        CHECK(ledger_income(&ledger, t - 1, t) >= known);
    }
    for (int i = 0; i < ledger.rat_count; i++) {
        const RatTally *r = &ledger.rats[i];
        int sum = 0;
        for (int d = 0; d < DID_COUNT; d++) {
            sum += r->did[d];
        }
        CHECK(sum == r->turns);
        CHECK(r->turns <= a->turn - r->born);
        CHECK(!r->alive || r->turns == a->turn - r->born);
        CHECK(ledger_busy(r) >= 0 && ledger_busy(r) <= 100);
        CHECK(ledger_rat(&ledger, r->id) == r);
        delivered += r->delivered;
        alive += r->alive;
    }
    CHECK(alive == arena_colony_alive(a));
    CHECK(delivered > 0);
    CHECK(ledger_rat(&ledger, -1) == NULL);
}

static void test_books(void)
{
    for (uint32_t seed = 1; seed <= 3; seed++) {
        begin(seed);
        play_until(60);
        check_books();
        play_until(MATCH_MAX_TURNS);
        check_books();
    }
}

/* Field by field: what lies between them is nobody's. */
static bool same_rat(const RatTally *a, const RatTally *b)
{
    return a->id == b->id && a->kind == b->kind && a->alive == b->alive && a->born == b->born && a->turns == b->turns &&
           memcmp(a->did, b->did, sizeof a->did) == 0 && a->gathered == b->gathered && a->delivered == b->delivered && a->hurt == b->hurt;
}

/* A run taken up from a save has the inputs and nothing else. */
static void test_rebuild(void)
{
    begin(2);
    play_until(90);
    ledger_rebuild(&again, &match);
    CHECK(again.last == ledger.last && again.rat_count == ledger.rat_count);
    CHECK(memcmp(again.at, ledger.at, sizeof again.at) == 0);
    for (int i = 0; i < again.rat_count; i++) {
        CHECK(same_rat(&again.rats[i], &ledger.rats[i]));
    }
    /* and goes on from there */
    ledger = again;
    play_until(130);
    check_books();
    /* the steps of the last turn are read from the inputs too */
    int steps = 0;
    for (int i = 0; i < match.arena.unit_count; i++) {
        steps += match.arena.units[i].side == SIDE_COLONY ? match_steps(&match, i) : 0;
    }
    CHECK(steps == ledger.at[ledger.last].steps - ledger.at[ledger.last - 1].steps && steps > 0);
}

void test_ledger(void)
{
    test_books();
    test_rebuild();
    bot_free(&bot);
    bot_free(&foe);
}
