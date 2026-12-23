#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/scenarios.h"
#include "core/play_clock.h"

/* The autonomous mode is only time going by: with no key at all the turns
 * follow one another to the end, and how fast, or how unevenly, changes
 * nothing in the match. */
static void plays_alone(BotProgram *bot)
{
    static const int rates[] = {1, 2, 4, 8, 20, 60, 200};
    static const double frames[] = {1.0 / 60, 1.0 / 144, 0.1, 1.0 / 60, 0.05};
    static Match m;
    uint32_t hash = 0;
    int turns = 0;
    for (int r = 0; r < (int)(sizeof rates / sizeof rates[0]); r++) {
        memset(&m, 0, sizeof m);
        memset(bot->last, 0, sizeof bot->last);
        match_restart(&m, &(MatchStart){.scenario = &scenario_migalhas, .seed = 7}, 1);
        double clock = 0.0;
        double age = 0.0;
        for (int f = 0; m.arena.outcome == OUTCOME_RUNNING && f < 200000; f++) {
            const double dt = frames[f % 5];
            clock += dt;
            age += dt;
            while (m.arena.outcome == OUTCOME_RUNNING && live_due(&clock, rates[r])) {
                match_play_turn(&m, &(Programs){.colony = bot});
            }
            live_settle(&clock, rates[r]);
        }
        CHECK(m.arena.outcome != OUTCOME_RUNNING);
        CHECK(m.arena.turn <= age * rates[r] + 1 && m.arena.turn + 2 >= (rates[r] < 60 ? age * rates[r] : 0));
        if (r == 0) {
            hash = arena_hash(&m.arena);
            turns = m.arena.turn;
        }
        CHECK(arena_hash(&m.arena) == hash && m.arena.turn == turns);
    }
    double late = 5.0; /* a long stall, or a much faster speed than before */
    live_settle(&late, 2);
    CHECK(live_due(&late, 2) && !live_due(&late, 2)); /* one turn, not ten in a rush */
}

void test_match(void)
{
    static Match m;
    static BotProgram bot;
    Worktree wt;
    wt_init(&wt);
    arena_starter_project(&wt);
    bot_init(&bot);
    CHECK(bot_build(&bot, &wt));
    plays_alone(&bot);

    memset(&m, 0, sizeof m);
    match_restart(&m, &(MatchStart){.scenario = &scenario_migalhas, .seed = 7}, 1);
    CHECK(!m.previous.valid);
    CHECK(match_events_kept(&m) == 0 && match_turns_kept(&m) == 0);

    /* the ring keeps the newest turns, oldest first */
    for (int i = 0; i < MATCH_TURNS + 10; i++) {
        match_play_turn(&m, &(Programs){.colony = &bot});
    }
    CHECK(match_turns_kept(&m) == MATCH_TURNS);
    CHECK(match_turn(&m, 0)->turn == 11);
    CHECK(match_turn(&m, MATCH_TURNS - 1)->turn == m.arena.turn);
    int kept = match_events_kept(&m);
    CHECK(kept > 0 && match_event(&m, 0)->turn <= match_event(&m, kept - 1)->turn);

    /* a restart keeps the match just left, for the comparison */
    MatchSummary before = match_summary(&m, 1);
    match_restart(&m, &(MatchStart){.scenario = &scenario_migalhas, .seed = 7}, 1);
    CHECK(m.previous.valid && m.previous.turn == before.turn && m.previous.refused == before.refused);
    CHECK(m.arena.turn == 0 && m.steps == 0);
    /* restarting before any turn does not lose it */
    match_restart(&m, &(MatchStart){.scenario = &scenario_migalhas, .seed = 8}, 2);
    CHECK(m.previous.turn == before.turn);

    /* once over, nothing more happens */
    while (m.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&m, &(Programs){.colony = &bot});
    }
    int turn = m.arena.turn;
    CHECK(match_play_turn(&m, &(Programs){.colony = &bot}) == 0 && m.arena.turn == turn);
    bot_free(&bot);
    wt_free(&wt);
}
