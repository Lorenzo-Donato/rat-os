#include "test.h"

#include <stdio.h>
#include <string.h>

#include "arena/match.h"
#include "arena/reactions.h"
#include "arena/rules.h"
#include "battle/difficulty.h"

/* What the game tells a program when something happens to its colony, and
 * the count of what went by without a function to hear it. */

static Arena world;
static BotProgram bot;
static TurnInput input;
static BotReport reports[ARENA_MAX_UNITS];
static BotReport mind;
static ArenaLog news;

static void write_bot(const char *code)
{
    Worktree wt;
    wt_init(&wt);
    CHECK(wt_write(&wt, "bot.c", code) == WT_OK);
    bot_free(&bot);
    CHECK(bot_build(&bot, &wt));
    wt_free(&wt);
}

static void say(ArenaEvent ev)
{
    news.events[news.count++] = ev;
}

static void think(Side side)
{
    memset(&input, 0, sizeof input);
    bot_plan(&bot, &world, side, EVERY_PILOT, &news, &input, reports, &mind);
}

static void test_news(void)
{
    static const char listener[] =
        "void on_rat_lost(int x, int y) { printf(\"rat %d %d;\", x, y); }\n"
        "void on_work_lost(int kind, int x, int y) { printf(\"work %d %d %d;\", kind == FARM, x, y); }\n"
        "void on_nest_hit(int left) { printf(\"nest %d;\", left); }\n"
        "void on_hungry(int missing) { printf(\"hungry %d;\", missing); }\n"
        "void on_enemy_spell(int spell) { printf(\"spell %d;\", spell == RUSH); }\n"
        "void on_colony_turn(void) { printf(\"turn\"); }\n"
        "void on_turn_started(void) { stay(); }\n";
    arena_generate(&world, &(BattleSetup){.size = 12}, 5);
    world.turn = 3;
    const Colony *c = &world.colony[SIDE_COLONY];
    write_bot(listener);
    news.count = 0;
    say((ArenaEvent){.kind = EV_DIED, .unit = 1, .x = 4, .y = 5, .side = SIDE_COLONY});
    say((ArenaEvent){.kind = EV_DIED, .unit = 2, .x = 6, .y = 6, .side = SIDE_RIVAL}); /* not ours */
    say((ArenaEvent){.kind = EV_RUINED, .unit = -1, .other = BUILD_FARM, .x = 2, .y = 3, .side = SIDE_COLONY});
    say((ArenaEvent){.kind = EV_STRUCK, .unit = 2, .x = c->nest_x, .y = c->nest_y, .value = 2, .side = SIDE_RIVAL});
    say((ArenaEvent){.kind = EV_STRUCK, .unit = 4, .x = c->nest_x, .y = c->nest_y, .value = 2, .side = SIDE_RIVAL});
    say((ArenaEvent){.kind = EV_HUNGRY, .unit = -1, .value = 7, .side = SIDE_COLONY});
    say((ArenaEvent){.kind = EV_CAST, .unit = -1, .value = SPELL_RUSH, .side = SIDE_RIVAL});
    say((ArenaEvent){.kind = EV_CAST, .unit = -1, .value = SPELL_FLOW, .side = SIDE_COLONY}); /* its own */
    think(SIDE_COLONY);
    char want[160];
    snprintf(want, sizeof want, "rat 4 5;work 1 2 3;nest %d;hungry 7;spell 1;turn", c->nest_hp);
    CHECK(strcmp(mind.output, want) == 0);
    CHECK(mind.missed == 1u << CB_CRAFT || mind.missed == 0);
    /* the other side hears the same match from its own place */
    think(SIDE_RIVAL);
    CHECK(strcmp(mind.output, "rat 6 6;spell 0;turn") == 0);
    /* a crash in a notice is the colony's crash: no orders that turn */
    write_bot("void on_rat_lost(int x, int y) { int z = 0; x = y / z; }\nvoid on_colony_turn(void) { recruit(WORKER); }\nvoid on_turn_started(void) { stay(); }\n");
    think(SIDE_COLONY);
    CHECK(mind.failed && input.orders[SIDE_COLONY].recruit == 0);
}

/* What the screen says of an event is what the program is told. */
static void test_names(void)
{
    arena_generate(&world, &(BattleSetup){.size = 12}, 5);
    const ArenaEvent lost = {.kind = EV_DIED, .unit = 1, .side = SIDE_COLONY};
    const ArenaEvent bite = {.kind = EV_BITE, .unit = 2, .other = world.units[0].id, .side = side_other(world.units[0].side)};
    const ArenaEvent nest = {.kind = EV_RUINED, .unit = -1, .other = KIND_NONE, .side = SIDE_COLONY};
    CHECK(notice_of(&world, &lost, SIDE_COLONY) == CB_RAT_LOST && notice_of(&world, &lost, SIDE_RIVAL) == CB_COUNT);
    CHECK(notice_of(&world, &bite, world.units[0].side) == CB_UNIT_DAMAGED && notice_of(&world, &bite, bite.side) == CB_COUNT);
    CHECK(notice_of(&world, &nest, SIDE_COLONY) == CB_COUNT);
    CHECK(notice_of(&world, &(ArenaEvent){.kind = EV_CAST, .side = SIDE_RIVAL}, SIDE_COLONY) == CB_ENEMY_SPELL);
}

/* With an ally each has the colony every other turn, and neither misses
 * what happened in the other's. */
static void test_shared(void)
{
    static Match match;
    static BotProgram friend;
    static BotProgram foe;
    /* the board is one for both: each counts in its own slots */
    static const char counter[] =
        "void on_round_started(int event) { share(%d, shared(%d) + 1); }\n"
        "void on_rat_lost(int x, int y) { share(%d, shared(%d) + 1); }\n"
        "void on_colony_turn(void) { printf(\"%%d %%d\", shared(%d), shared(%d)); }\n"
        "void on_turn_started(void) { move(turn() %% 4); }\n";
    char mine[400];
    char theirs[400];
    snprintf(mine, sizeof mine, counter, 10, 10, 11, 11, 10, 11);
    snprintf(theirs, sizeof theirs, counter, 20, 20, 21, 21, 20, 21);
    Worktree wt;
    wt_init(&wt);
    CHECK(wt_write(&wt, "bot.c", theirs) == WT_OK && bot_build(&friend, &wt) && bot_build(&foe, &wt));
    wt_free(&wt);
    write_bot(mine);
    const MatchStart s = {.setup = {.size = 12, .terrain = TERRAIN_PLAIN, .pace = PACE_NORMAL}, .seed = 4};
    match_restart(&match, &s, 0);
    CHECK(match.arena.round_every % 2 == 1); /* the case that went wrong */
    const Programs programs = {.colony = &bot, .ally = &friend, .rival = &foe};
    int rounds[2] = {0, 0};
    int lost[2] = {0, 0};
    for (int i = 0; i < 81 && match.arena.outcome == OUTCOME_RUNNING; i++) {
        if (i == 5 || i == 6) { /* a loss in each one's turn */
            match.log.events[match.log.count++] = (ArenaEvent){.kind = EV_DIED, .unit = 1, .x = 4, .y = 5, .side = SIDE_COLONY};
        }
        match_play_turn(&match, &programs);
        const BotReport *told = &match.minds[SIDE_COLONY];
        CHECK(told->ally == (i % 2 == 1) && sscanf(told->output, "%d %d", &rounds[i % 2], &lost[i % 2]) == 2);
    }
    CHECK(rounds[0] == 4 && rounds[1] == 4); /* turns 0, 25, 50 and 75 */
    CHECK(lost[0] >= 2 && lost[0] == lost[1]);
    bot_free(&friend);
    bot_free(&foe);
}

static void test_count(void)
{
    static Match match;
    static Reactions told;
    static BotProgram foe;
    const MatchStart s = {.setup = {.size = 12, .terrain = TERRAIN_PLAIN, .pace = PACE_WILD}, .seed = 4};
    write_bot("int seen = 0;\nvoid on_round_started(int event) { seen = event; }\nvoid on_turn_started(void) { move(NORTH); }\n");
    Worktree wt;
    wt_init(&wt);
    CHECK(wt_write(&wt, "bot.c", "void on_turn_started(void) { stay(); }\n") == WT_OK);
    CHECK(bot_build(&foe, &wt));
    wt_free(&wt);
    match_restart(&match, &s, 0);
    reactions_start(&told);
    const Programs programs = {.colony = &bot, .rival = &foe};
    for (int i = 0; i < 40; i++) {
        match_play_turn(&match, &programs);
        reactions_note(&told, &match);
    }
    CHECK(match.arena.turn == 40 && told.last == 40);
    const Told rounds = reactions_sum(&told, CB_ROUND_STARTED, 1, 40);
    CHECK(rounds.heard >= 3 && rounds.missed == 0);
    const Told walls = reactions_sum(&told, CB_ROUTE_BLOCKED, 1, 40);
    CHECK(walls.heard == 0 && walls.missed > 20);
    Callback worst = CB_COUNT;
    int times = 0;
    CHECK(reactions_worst(&told, 1, 40, &worst, &times) && worst == CB_ROUTE_BLOCKED && times == walls.missed);
    reactions_cut(&told, 10);
    CHECK(reactions_sum(&told, CB_ROUTE_BLOCKED, 1, 40).missed < walls.missed);
    /* every notice has a name, and is one the game calls */
    for (int i = 0; i < notice_count(); i++) {
        CHECK(strncmp(bot_callback_name(notice_at(i)), "on_", 3) == 0);
    }
    bot_free(&foe);
}

void test_notices(void)
{
    test_news();
    test_names();
    test_shared();
    test_count();
    bot_free(&bot);
}
