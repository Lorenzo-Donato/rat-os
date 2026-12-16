#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/scenarios.h"

void test_match(void)
{
    static Match m;
    static BotProgram bot;
    Worktree wt;
    wt_init(&wt);
    arena_starter_project(&wt);
    bot_init(&bot);
    CHECK(bot_build(&bot, &wt));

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
