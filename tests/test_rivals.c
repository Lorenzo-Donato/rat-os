/* The rivals: how they search, supply, repair and fight. */
#include <string.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "arena/run_code.h"
#include "battle/battles.h"
#include "battle/conquest.h"
#include "battle/difficulty.h"
#include "battle/league.h"
#include "test.h"
#include "battle_tests.h"

/* Exercise the actual rival search under interference. Same distance:
 * left column first, upper cell before lower, then the right tip. */
void test_rival_search(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    Worktree wt;
    wt_init(&wt);
    rival_project(7, &wt);
    wt_write(&wt, "colonia.c", "#include \"rodada.h\"\n"
             "void on_turn_started(void) {\n"
             "    int x, y;\n"
             "    if (seek(CRUMBS, &x, &y)) remember(0, x*100+y);\n"
             "    else remember(0, -1);\n"
             "}\n");
    bot_init(&bot);
    CHECK(bot_build(&bot, &wt));
    wt_free(&wt);
    battle_open_field(false);
    Unit *u = battle_loner(UNIT_ENGINEER);
    battle_world.now = ROUND_JAMMING;
    Colony *c = &battle_world.colony[SIDE_COLONY];
    memset(c->seen, TILE_FLOOR, sizeof c->seen);
    static const int cells[] = {403, 601, 605, 803};
    /* North and south at distance two from (6,3). */
    for (int i = 0; i < 4; i++) c->seen[cells[i] % 100][cells[i] / 100] = TILE_CRUMBS;
    for (int i = 0; i <= 4; i++) {
        BotReport mind;
        bot_plan(&bot, &battle_world, SIDE_COLONY, EVERY_PILOT, NULL, &battle_input, reports, &mind);
        CHECK(!reports[0].failed && u->memory[0] == (i < 4 ? cells[i] : -1));
        if (i < 4) c->seen[cells[i] % 100][cells[i] / 100] = TILE_FLOOR;
    }
    memset(&battle_input, 0, sizeof battle_input);
    bot_free(&bot);
}

void test_rival_supply(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    BotReport mind;
    CHECK(battle_ready(&bot, 7));
    arena_generate(&battle_world, &(BattleSetup){.size = 64}, 5);
    Colony *c = &battle_world.colony[SIDE_COLONY];
    c->stored = 3;
    c->shared[6] = MAT_WOOD;
    memset(&battle_input, 0, sizeof battle_input);
    bot_plan(&bot, &battle_world, SIDE_COLONY, EVERY_PILOT, NULL, &battle_input, reports, &mind);
    CHECK(!mind.failed && !c->shared[6] && !battle_input.orders[0].recruit && !battle_input.orders[0].research);

    /* After farm and tower, only an early surplus changes the plan. */
    c->shared[3] = 2;
    battle_world.now = ROUND_CALM;
    for (int i = 0; i < 3; i++) {
        battle_world.turn = i == 2 ? 60 : 59;
        c->stored = i == 0 ? 8 : 9;
        memset(&battle_input, 0, sizeof battle_input);
        bot_plan(&bot, &battle_world, SIDE_COLONY, EVERY_PILOT, NULL, &battle_input, reports, &mind);
        CHECK(!mind.failed && c->shared[7] == (i == 1));
    }
    bot_free(&bot);
    memset(&battle_input, 0, sizeof battle_input);
}

void test_rival_repairs(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    battle_open_field(false);
    battle_loner(UNIT_ENGINEER);
    CHECK(battle_ready(&bot, 7));
    bot_play_turn(&bot, &battle_world, &battle_events, reports);
    /* No trap or work nearby. The old full patrol used 282 steps.
     * Keep this below the next 50-step initiative band. */
    CHECK(!reports[0].failed && reports[0].steps > 0 && reports[0].steps < 250);
    bot_free(&bot);

    battle_open_field(false);
    battle_loner(UNIT_ENGINEER);
    for (int i = 0; i < 3; i++) {
        battle_order(ACT_BUILD, BUILD_TOWER);
        battle_turn();
    }
    int at = arena_building_at(&battle_world, 7, 3);
    CHECK(at >= 0);
    if (at < 0) return;
    CHECK(battle_ready(&bot, 7));
    battle_world.buildings[at].hp = 2;
    /* A remembered resource during jamming must neither block a repair
     * nor be replaced by its cooldown. */
    battle_world.units[0].memory[5] = 8;
    battle_world.units[0].memory[6] = 10;
    battle_world.colony[0].goods[MAT_WOOD - 1] = 5;
    bot_play_turn(&bot, &battle_world, &battle_events, reports);
    CHECK(battle_world.buildings[at].hp > 2 && battle_told(EV_REPAIRED, -1));
    CHECK(battle_world.colony[0].goods[MAT_WOOD - 1] == 4);
    CHECK(battle_world.units[0].memory[5] == 8 && battle_world.units[0].memory[6] == 10);
    CHECK(battle_world.units[0].memory[4] == battle_world.turn + 2);
    bot_free(&bot);
}

/* A pocket between a loaded rat and the nest. The colony learns the way
 * out; walking by distance alone never leaves it. */
void test_rival_trail(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    CHECK(battle_ready(&bot, 1));
    battle_open_field(false);
    Unit *u = battle_loner(UNIT_WORKER);
    for (int i = 1; i < battle_world.unit_count; i++) {
        battle_world.units[i].alive = battle_world.units[i].side != SIDE_COLONY;
    }
    for (int k = 1; k <= 4; k++) battle_world.tile[k][4] = TILE_WALL;
    for (int k = 5; k <= 6; k++) battle_world.tile[4][k] = TILE_WALL;
    memset(battle_world.colony[SIDE_COLONY].seen, TILE_FLOOR, sizeof battle_world.colony[SIDE_COLONY].seen);
    u->x = 5;
    u->y = 3;
    u->load = MAT_BYTES;
    u->cargo = u->cargo_max;
    int turns = 0;
    while (u->alive && u->delivered == 0 && turns < 120) {
        bot_play_turn(&bot, &battle_world, &battle_events, reports);
        CHECK(!reports[0].failed);
        turns++;
    }
    CHECK(u->delivered > 0);
    bot_free(&bot);
}

/* The price of a work already chosen is not spent on one more rat. */
void test_rival_savings(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    CHECK(battle_ready(&bot, 3));
    for (int chosen = 0; chosen < 2; chosen++) {
        BotReport mind;
        battle_open_field(false);
        Colony *c = &battle_world.colony[SIDE_COLONY];
        battle_world.turn = 20;
        c->shared[3] = 9; /* nothing left in the plan */
        c->shared[0] = chosen ? BUILD_FARM : KIND_NONE;
        c->shared[1] = 4;
        c->shared[2] = 4;
        c->shared[4] = 19;
        c->goods[MAT_WOOD - 1] = 8;
        c->stored = arena_price(&battle_world, SIDE_COLONY, UNIT_SOLDIER) + 3;
        battle_world.buildings[0] = (Building){.kind = BUILD_BARRACKS, .side = SIDE_COLONY, .x = 1, .y = 4, .hp = 12, .level = 1};
        battle_world.building_count = 1;
        battle_world.tile[4][1] = TILE_BUILDING;
        bot_plan(&bot, &battle_world, SIDE_COLONY, EVERY_PILOT, NULL, &battle_input, reports, &mind);
        CHECK(!mind.failed && battle_input.orders[SIDE_COLONY].recruit == (chosen ? 0 : UNIT_SOLDIER));
    }
    bot_free(&bot);
    memset(&battle_input, 0, sizeof battle_input);
}

/* who plays home, who plays rival; -1 is the player's starter. */
static Outcome battle(int home, int rival, int size, uint32_t seed, bool faults)
{
    static BotProgram a;
    static BotProgram b;
    CHECK(battle_ready(&a, home) && battle_ready(&b, rival));
    match_restart(&battle_match, &(MatchStart){.setup = {.size = size, .terrain = TERRAIN_CAVES, .faults = faults}, .seed = seed}, 1);
    while (battle_match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&battle_match, &(Programs){.colony = &a, .rival = &b});
    }
    bot_free(&a);
    bot_free(&b);
    return battle_match.arena.outcome;
}

void test_battles(void)
{
    for (int r = 0; r < rival_count(); r++) {
        Outcome o = battle(r, (r + 1) % rival_count(), 12, 3, true);
        CHECK(o != OUTCOME_RUNNING && battle_match.arena.colony[SIDE_COLONY].stats.gathered > 0);
        /* the replay of what decided every turn ends in the same world */
        match_state_at(&battle_match, battle_match.arena.turn, &battle_world);
        CHECK(arena_hash(&battle_world) == arena_hash(&battle_match.arena) && battle_world.outcome == battle_match.arena.outcome);
        if (r == 0) {
            CHECK(battle_match.arena.colony[SIDE_COLONY].stats.faults > 0 && battle_match.arena.colony[SIDE_COLONY].debt > 0);
        }
    }
    battle(3, 1, 32, 2, false);
    CHECK(battle_match.arena.colony[SIDE_COLONY].stats.produced > 0 && battle_match.arena.building_count > 2);
    CHECK(battle(-1, 1, 32, 2, false) == OUTCOME_LOST_RIVAL); /* the starter is not enough */
}

/* A sector played by the project as it comes, or by someone who writes the
 * module and the task of every round: whose habits they have says player. */
static Outcome fight(int player, int sector, uint32_t luck)
{
    static BotProgram me;
    static BotProgram foe;
    const Conquest c = {.held = sector, .bytes = sector > 0 ? CONQUEST_LEAST : 0};
    const Battles b = conquest_battle(&c, battles());
    MatchStart start = {.setup = b.setup, .seed = b.seed, .slips = level_rules(LEVEL_INTERMEDIATE)->slips, .rival = b.foe.index};
    start.setup.luck = luck;
    bot_init(&me);
    bot_init(&foe);
    match_restart(&battle_match, &start, 1);
    Arena *a = &battle_match.arena;
    CHECK(a->run && a->max_turns == RUN_ROUNDS * a->round_every);
    while (a->outcome == OUTCOME_RUNNING) {
        if (player >= 0) {
            match_pick(&battle_match, run_rival_card(player, a, SIDE_COLONY));
            run_rival_adapt(&me, player, a, SIDE_COLONY, PART_SOLVES);
        } else if (!me.ok) {
            Worktree wt;
            wt_init(&wt);
            run_starter_project(&wt);
            me.locked = bot_locks(a, SIDE_COLONY);
            CHECK(bot_build(&me, &wt));
            wt_free(&wt);
        }
        match_play_turn(&battle_match, &(Programs){.colony = &me, .rival = &foe});
    }
    bot_free(&me);
    bot_free(&foe);
    return a->outcome;
}

/* The first sectors can be won, but not by leaving the project as it
 * comes: that wins a few in 100, when the cards go its way. */
void test_first_sectors(void)
{
    int lucky = 0;
    for (int sector = 0; sector < 3; sector++) {
        int stayed = 0;
        int adapted = 0;
        for (uint32_t luck = 0; luck < 4; luck++) {
            stayed += fight(-1, sector, luck) == OUTCOME_WON;
            adapted += fight(1, sector, luck) == OUTCOME_WON;
        }
        lucky += stayed;
        CHECK(stayed < adapted);
        CHECK(adapted >= 2);
    }
    CHECK(lucky <= 2); /* of 12 */
}

void test_league(void)
{
    static League l;
    Worktree wt;
    wt_init(&wt);
    Battles b = {.setup = {.size = 12}, .seed = 5};
    wt_write(&wt, "bot.c", "int x");
    CHECK(!league_start(&l, LEAGUE_EVERYONE, &b, &wt) && l.match == NULL);
    battle_starter_project(&wt);
    CHECK(league_start(&l, LEAGUE_EVERYONE, &b, &wt) && l.count == rival_count());
    int guard = 0;
    while (league_step(&l, 50) && guard++ < 1000) {
    }
    CHECK(l.now == l.count && l.match == NULL);
    for (int i = 0; i < l.count; i++) {
        CHECK(l.at[i].played && l.at[i].turns > 0 && l.at[i].outcome != OUTCOME_RUNNING);
    }
    CHECK(league_wins(&l) <= l.count);
    league_free(&l);
    wt_free(&wt);
}
