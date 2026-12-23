#include <string.h>

#include "arena/bot.h"
#include "arena/match.h"
#include "arena/rivals.h"
#include "arena/scenarios.h"
#include "stage.h"
#include "test.h"
#include "materials_tests.h"

/* What a colony lives on: materials, breath, pieces, vocations, the
 * archive, and the ways a battle ends. */

Colony *battle_home(void)
{
    return &world.colony[SIDE_COLONY];
}

void battle_act(ActionKind kind, int dir, int what)
{
    input.intents[0] = (Intent){kind, dir, 1, what};
    stage_turn();
}

void battle_deposit(Tile t, int amount, int x, int y)
{
    world.tile[y][x] = (int8_t)t;
    world.amount[y][x] = (uint8_t)amount;
}

/* --- materials --------------------------------------------------------------------- */

static void test_gathering(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    battle_deposit(TILE_GROVE, 2, 7, 3);
    battle_deposit(TILE_HEAP, 3, 5, 3);
    battle_act(ACT_GATHER, DIR_EAST, 0);
    CHECK(u->cargo == 1 && u->load == MAT_WOOD && stage_told(EV_GATHERED)->other == MAT_WOOD);
    battle_act(ACT_GATHER, DIR_WEST, 0);
    CHECK(stage_refused(REFUSE_MIXED)); /* one material at a time */
    battle_act(ACT_GATHER, DIR_EAST, 0);
    CHECK(world.tile[3][7] == TILE_FLOOR); /* emptied, it is gone */

    u->x = battle_home()->nest_x;
    u->y = battle_home()->nest_y + 1;
    int wood = arena_stock(&world, SIDE_COLONY, MAT_WOOD);
    int bytes = battle_home()->stored;
    battle_act(ACT_DROP, DIR_NORTH, 0);
    CHECK(arena_stock(&world, SIDE_COLONY, MAT_WOOD) == wood + 2 && battle_home()->stored == bytes && u->cargo == 0);

    battle_deposit(TILE_GROVE, 2, 7, 3);
    for (int t = 0; t < 24; t++) {
        stage_turn();
    }
    CHECK(world.amount[3][7] == 4); /* left with something, it grows */
}

static void test_quarry(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    battle_deposit(TILE_WALL, 0, 7, 3);
    for (int t = 0; t < 4; t++) {
        CHECK(world.tile[3][7] == TILE_WALL);
        battle_act(ACT_DIG, DIR_EAST, 0);
    }
    CHECK(world.tile[3][7] == TILE_FLOOR && u->load == MAT_STONE && u->cargo == 3);

    u = stage_open(UNIT_MINER);
    battle_deposit(TILE_WALL, 0, 7, 3);
    battle_act(ACT_DIG, DIR_EAST, 0);
    CHECK(world.tile[3][7] == TILE_FLOOR && u->cargo == 5);
}

static void test_works_cost_materials(void)
{
    stage_open(UNIT_WORKER);
    battle_home()->stored = 100;
    battle_home()->goods[MAT_WOOD - 1] = 3;
    battle_act(ACT_BUILD, DIR_EAST, BUILD_FARM);
    CHECK(stage_refused(REFUSE_POOR)); /* bytes do not stand for wood */
    battle_home()->goods[MAT_WOOD - 1] = 4;
    battle_act(ACT_BUILD, DIR_EAST, BUILD_FARM);
    CHECK(battle_home()->stored == 92 && battle_home()->goods[MAT_WOOD - 1] == 0);

    world.buildings[0].work = 0;
    battle_act(ACT_SALVAGE, DIR_EAST, 0);
    CHECK(stage_told(EV_SALVAGED) != NULL && world.tile[3][7] == TILE_FLOOR && battle_home()->goods[MAT_WOOD - 1] == 2 && battle_home()->stored == 92); /* materials come back, bytes do not */

    stage_open(UNIT_WORKER);
    stage_raise(SIDE_RIVAL, BUILD_FARM, 7, 3);
    battle_act(ACT_SALVAGE, DIR_EAST, 0);
    CHECK(stage_refused(REFUSE_NOT_YOURS));
}

static void test_loot(void)
{
    Unit *u = stage_open(UNIT_SOLDIER);
    Unit *foe = &world.units[stage_other()];
    foe->x = u->x + 1;
    foe->y = u->y;
    foe->hp = 1;
    int scrap = battle_home()->goods[MAT_SCRAP - 1];
    battle_act(ACT_ATTACK, DIR_EAST, 0);
    CHECK(!foe->alive && battle_home()->goods[MAT_SCRAP - 1] == scrap + 2 && stage_told(EV_LOOT) != NULL);
}

/* --- breath ------------------------------------------------------------------------- */

static void test_breath(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    u->breath = 1;
    battle_act(ACT_MOVE, DIR_EAST, 0);
    CHECK(u->x == 7 && u->breath == 0);
    battle_act(ACT_MOVE, DIR_EAST, 0);
    CHECK(stage_refused(REFUSE_TIRED) && u->x == 7 && u->breath == 4); /* it rested instead */

    u->cargo = 3;
    u->load = MAT_STONE; /* weighs 6, and a worker's back takes 4 */
    battle_act(ACT_MOVE, DIR_EAST, 0);
    CHECK(u->breath == 2);
    u->item = ITEM_BOOTS;
    battle_act(ACT_MOVE, DIR_WEST, 0);
    CHECK(u->breath == 1);

    stage_raise(SIDE_COLONY, BUILD_INN, 7, 4);
    stage_turn();
    CHECK(u->breath == 13);

    u->breath = 5;
    world.buildings[0].kind = BUILD_KITCHEN;
    battle_home()->stored = 1;
    battle_act(ACT_GATHER, DIR_NORTH, 0); /* refused: but the soup is served all the same */
    CHECK(stage_told(EV_FED) != NULL && battle_home()->stored == 0 && u->breath >= 25);
}

static void test_clinic(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    stage_raise(SIDE_COLONY, BUILD_CLINIC, 7, 3);
    u->hp = 2;
    u->heat = 60;
    stage_turn();
    CHECK(u->hp == 3 && u->heat <= 35);
}

/* A field of the trail knows nothing of all this. */
static void test_fields_stay_simple(void)
{
    static Arena a;
    const ArenaScenario *sc = &scenario_migalhas;
    CHECK(arena_load(&a, sc, 7) && a.goal_kind != GOAL_RIVAL);
    static TurnInput in;
    for (int t = 0; t < 60 && a.outcome == OUTCOME_RUNNING; t++) {
        memset(&in, 0, sizeof in);
        in.intents[0] = (Intent){ACT_MOVE, t % 2 == 0 ? DIR_EAST : DIR_WEST, 1, 0};
        arena_resolve_turn(&a, &in, &events);
        CHECK(!stage_refused(REFUSE_TIRED));
    }
}

/* --- from the program ------------------------------------------------------------------------------- */

static Match match;

static void build(BotProgram *bot, const char *code)
{
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", code);
    bot_init(bot);
    CHECK(bot_build(bot, &wt));
    wt_free(&wt);
}

/* Both sides run the same code with an on_craft: what it did there is
 * what the piece comes out as, and the replay tells the same. */
static void test_craft_program(void)
{
    static const char *const bodies[] = {
        "for (int i = 1; i < n; i++) { int h = p[i]; int k = i - 1;\n"
        "  while (k >= 0 && p[k] > h) { p[k + 1] = p[k]; k--; } p[k + 1] = h; }",
        "int *aux = malloc(n * sizeof(int)); for (int i = 0; i < n; i++) { aux[i] = p[i]; }\n"
        "for (int i = 0; i < n; i++) { int low = 0; for (int k = 1; k < n; k++) { if (aux[k] < aux[low]) { low = k; } }\n"
        "  p[i] = aux[low]; aux[low] = 1000; } free(aux);",
        "for (int i = 0; i < n; i++) { p[i] = i; }", /* in order, but not the same pieces */
        "p[n] = 0;",
    };
    static BotProgram bot;
    static Arena again;
    for (int i = 0; i < 4; i++) {
        char code[900];
        snprintf(code, sizeof code, "void on_craft(int *p, int n) { %s }\nvoid on_colony_turn(void) { craft(BAG); }\nvoid on_turn_started(void) { }\n", bodies[i]);
        build(&bot, code);
        match_restart(&match, &(MatchStart){.setup = {.size = 12}, .seed = 5}, 1);
        for (int s = 0; s < COLONIES; s++) { /* a workshop for each, at once */
            const int x = s == 0 ? 5 : 6;
            match.arena.tile[5][x] = TILE_BUILDING;
            match.arena.buildings[match.arena.building_count++] = (Building){.kind = BUILD_WORKSHOP, .side = (Side)s, .x = x, .y = 5, .hp = 10, .level = 1};
        }
        for (int t = 0; t < 20; t++) {
            match_play_turn(&match, &(Programs){.colony = &bot});
        }
        const ColonyStats *st = &match.arena.colony[SIDE_COLONY].stats;
        CHECK(st->crafted == 1 && st->fine == (i < 2));
        bot_free(&bot);
    }

    build(&bot, "int kept(int *v) { return v[0]; }\n"
                "int aim(void) { return 7; }\n" /* a name the game took later */
                "void on_colony_turn(void) { adopt(TINKERS); if (turn() == 3) { recruit(WORKER); } share(0, aim()); }\n"
                "void on_turn_started(void) { if (shared(0) != 7) { move(EAST); } gather(turn() % 4); }\n");
    match_restart(&match, &(MatchStart){.setup = {.size = 12, .pace = PACE_WILD}, .seed = 9}, 1);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &(Programs){.colony = &bot, .rival = NULL});
    }
    CHECK(match.arena.colony[SIDE_COLONY].stats.walked == 0 && match.arena.colony[SIDE_COLONY].vocation == VOCATION_TINKERS);
    match_state_at(&match, match.arena.turn, &again);
    CHECK(arena_hash(&again) == arena_hash(&match.arena));
    bot_free(&bot);
}

/* A whole battle between two rivals that gather, craft and raise works:
 * the record gives the same battle back. */
static void test_rich_replay(void)
{
    static BotProgram bots[2];
    static Arena again;
    for (int pair = 1; pair < rival_count(); pair++) {
        for (int i = 0; i < 2; i++) {
            Worktree wt;
            wt_init(&wt);
            rival_project(i == 0 ? pair : 1, &wt);
            bot_init(&bots[i]);
            CHECK(bot_build(&bots[i], &wt));
            wt_free(&wt);
        }
        match_restart(&match, &(MatchStart){.setup = {.size = 32, .pace = PACE_NORMAL}, .seed = 3}, 1);
        while (match.arena.outcome == OUTCOME_RUNNING) {
            match_play_turn(&match, &(Programs){.colony = &bots[0], .rival = &bots[1]});
            CHECK(!match.minds[0].failed && !match.minds[1].failed);
        }
        const ColonyStats *st = &match.arena.colony[SIDE_COLONY].stats;
        CHECK(st->hauled[MAT_WOOD] + st->hauled[MAT_STONE] > 0);
        match_state_at(&match, match.arena.turn, &again);
        CHECK(arena_hash(&again) == arena_hash(&match.arena));
        bot_free(&bots[0]);
        bot_free(&bots[1]);
    }
}

void test_materials(void)
{
    test_words();
    test_api_costs();
    test_examples();
    test_written_costs();
    test_gathering();
    test_quarry();
    test_works_cost_materials();
    test_loot();
    test_breath();
    test_clinic();
    test_fields_stay_simple();
    test_slinger();
    test_crafting();
    test_piles();
    test_vocations();
    test_archive();
    test_ways();
    test_craft_program();
    test_rich_replay();
}
