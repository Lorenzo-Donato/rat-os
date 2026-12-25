/* Works, repairs, the economy and the faults of a battle. */
#include <string.h>

#include "arena/rules.h"
#include "guide/handbook.h"
#include "test.h"
#include "battle_tests.h"

void test_repair_lesson(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    const HandbookPage *page = handbook_page(handbook_index("repair"));
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        const char *source = strstr(page->body[lang], "  void on_turn_started");
        const char *end = source ? strstr(source, "\n# ") : NULL;
        CHECK(end && end - source < 512);
        if (!end || end - source >= 512) return;
        char code[512];
        snprintf(code, sizeof code, "%.*s", (int)(end - source), source);
        Worktree wt;
        wt_init(&wt);
        wt_write(&wt, "bot.c", code);
        bot_init(&bot);
        bool built = bot_build(&bot, &wt);
        wt_free(&wt);
        CHECK(built);
        if (!built) {
            bot_free(&bot);
            return;
        }
        battle_open_field(false);
        battle_loner(UNIT_ENGINEER);
        for (int i = 0; i < 3; i++) {
            battle_order(ACT_BUILD, BUILD_TOWER);
            battle_turn();
        }
        int at = arena_building_at(&battle_world, 7, 3);
        CHECK(at >= 0);
        if (at >= 0) {
            Building *tower = &battle_world.buildings[at];
            int full = works_full_hp(&battle_world, tower);
            int stored = battle_world.colony[SIDE_COLONY].stored;
            int wood = battle_world.colony[0].goods[MAT_WOOD - 1];
            int stone = battle_world.colony[0].goods[MAT_STONE - 1];
            tower->hp = full - 1;
            battle_world.colony[0].visible[3][7] = false;
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            CHECK(tower->hp == full - 1 && !battle_told(EV_REPAIRED, -1));
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            CHECK(tower->hp == full && battle_told(EV_REPAIRED, 1));
            CHECK(battle_world.colony[SIDE_COLONY].stored == stored);
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            CHECK(battle_world.colony[0].goods[MAT_WOOD - 1] == wood - 1);
            CHECK(tower->hp == full + (full + 3) / 4 && battle_told(EV_REINFORCED, (full + 3) / 4));
            CHECK(arena_integrity(&battle_world, tower) == 125);
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            CHECK(!battle_told(EV_REINFORCED, -1) && battle_world.colony[0].goods[MAT_STONE - 1] == stone - 1);
            tower->side = SIDE_RIVAL;
            tower->hp = 1;
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            CHECK(battle_told(EV_RUINED, -1) && battle_told(EV_LOOT, -1) && battle_world.tile[3][7] == TILE_FLOOR);
            battle_world.colony[0].stored = 50;
            battle_world.colony[0].goods[MAT_STONE - 1] = 10;
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            CHECK(battle_told(EV_BUILD_STARTED, 1) && tower->level == 1 && tower->work > 0);
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            bot_play_turn(&bot, &battle_world, &battle_events, reports);
            CHECK(battle_told(EV_BUILT, 1) && tower->work == 0);
        }
        bot_free(&bot);
    }
}

void test_last_material(void)
{
    battle_open_field(false);
    battle_loner(UNIT_ENGINEER);
    Colony *home = &battle_world.colony[0];
    int other = arena_add_unit(&battle_world, SIDE_COLONY, UNIT_ENGINEER, 7, 4);
    CHECK(other >= 0);
    if (other < 0) return;
    for (int i = 0; i < 2; i++) {
        battle_order(ACT_BUILD, BUILD_TOWER);
        battle_turn();
    }
    /* Two workers finishing one order must not buy a second level. */
    home->stored = 80;
    home->goods[MAT_STONE - 1] = 30;
    battle_order(ACT_BUILD, BUILD_TOWER);
    battle_input.intents[other] = (Intent){ACT_BUILD, DIR_NORTH, 1, BUILD_TOWER};
    battle_turn();
    int at = arena_building_at(&battle_world, 7, 3);
    CHECK(at >= 0);
    if (at < 0) return;
    Building *tower = &battle_world.buildings[at];
    CHECK(tower->level == 1 && !tower->work && home->stored == 80);
    tower->hp = 5;
    home->goods[MAT_WOOD - 1] = 1;
    battle_order(ACT_REPAIR, 0);
    battle_input.intents[other] = (Intent){ACT_REPAIR, DIR_NORTH, 1, 0};
    battle_turn();
    CHECK(tower->hp == 8 && home->goods[MAT_WOOD - 1] == 0);
    CHECK(battle_told(EV_INVALID, REFUSE_WOOD));
    tower->hp = works_full_hp(&battle_world, tower);
    home->goods[MAT_STONE - 1] = 1;
    battle_order(ACT_REINFORCE, 0);
    battle_input.intents[other] = (Intent){ACT_REINFORCE, DIR_NORTH, 1, 0};
    battle_turn();
    CHECK(arena_integrity(&battle_world, tower) == 125 && home->goods[MAT_STONE - 1] == 0);
    CHECK(battle_told(EV_INVALID, REFUSE_REINFORCED));
}

void test_nest_fall(void)
{
    battle_open_field(false);
    Colony *home = &battle_world.colony[0];
    /* Clear the adjacent tiles and face the nest from opposite directions. */
    for (int i = 2; i < battle_world.unit_count; i++) battle_world.units[i].alive = false;
    Unit *engineer = battle_loner(UNIT_ENGINEER);
    engineer->x = home->nest_x + 1;
    engineer->y = home->nest_y;
    Unit *foe = &battle_world.units[1];
    foe->x = home->nest_x;
    foe->y = home->nest_y + 1;
    foe->attack = 1;
    home->nest_hp = 1;
    home->goods[MAT_WOOD - 1] = 1;
    battle_input.intents[0] = (Intent){ACT_REPAIR, DIR_WEST, 1, 0};
    battle_input.intents[1] = (Intent){ACT_ATTACK, DIR_NORTH, 1, 0};
    battle_turn();
    CHECK(home->nest_hp <= 0 && battle_world.way == WAY_FORCE && battle_world.outcome == OUTCOME_LOST_RIVAL);
    CHECK(battle_told(EV_RUINED, -1) && battle_told(EV_INVALID, REFUSE_INTERRUPTED));
    CHECK(!battle_told(EV_REPAIRED, -1) && home->goods[MAT_WOOD - 1] == 1);
}

void test_structural_conflicts(void)
{
    battle_open_field(false);
    Unit *engineer = battle_loner(UNIT_ENGINEER);
    Colony *home = &battle_world.colony[0];
    for (int i = 0; i < 3; i++) {
        battle_order(ACT_BUILD, BUILD_TOWER);
        battle_turn();
    }
    int at = arena_building_at(&battle_world, 7, 3);
    CHECK(at >= 0);
    if (at < 0) return;
    Building *b = &battle_world.buildings[at];
    Intent fix = {ACT_REPAIR, DIR_EAST, 1, 0};
    Intent brace = {ACT_REINFORCE, DIR_EAST, 1, 0};
    b->hp = 4;
    CHECK(arena_integrity(&battle_world, b) == 25);
    CHECK(arena_check(&battle_world, 0, &brace) == REFUSE_NEEDS_FULL);
    home->goods[MAT_WOOD - 1] = 0;
    CHECK(arena_check(&battle_world, 0, &fix) == REFUSE_WOOD);
    home->goods[MAT_WOOD - 1] = 1;
    b->hp = works_full_hp(&battle_world, b);
    CHECK(arena_check(&battle_world, 0, &fix) == REFUSE_NOTHING_BROKEN);
    home->goods[MAT_STONE - 1] = 0;
    CHECK(arena_check(&battle_world, 0, &brace) == REFUSE_STONE);
    home->goods[MAT_STONE - 1] = 1;
    engineer->kind = UNIT_WORKER;
    CHECK(arena_check(&battle_world, 0, &brace) == REFUSE_CLASS);
    engineer->kind = UNIT_ENGINEER;
    b->side = SIDE_RIVAL;
    CHECK(arena_check(&battle_world, 0, &brace) == REFUSE_NOT_YOURS);
    CHECK(arena_check(&battle_world, 0, &fix) == REFUSE_NOT_YOURS);
    b->side = SIDE_COLONY;
    Unit *foe = &battle_world.units[1];
    foe->x = 8;
    foe->y = 3;
    foe->hp = foe->max_hp = 30;
    foe->attack = 1;
    b->hp = 4;
    battle_input.intents[0] = fix;
    battle_input.intents[1] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
    battle_turn();
    CHECK(battle_told(EV_INVALID, REFUSE_INTERRUPTED) && !battle_told(EV_REPAIRED, -1));
    CHECK(b->hp < 4 && home->goods[MAT_WOOD - 1] == 1 && battle_told(EV_SHOT, 1));
    foe->attack = 99;
    battle_input.intents[0] = fix;
    battle_input.intents[1] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
    battle_turn();
    CHECK(battle_told(EV_RUINED, -1) && battle_told(EV_INVALID, REFUSE_INTERRUPTED));
    CHECK(!battle_told(EV_REPAIRED, -1) && home->goods[MAT_WOOD - 1] == 1);
    CHECK(arena_integrity(&battle_world, b) == 0 && arena_check(&battle_world, 0, &fix) != REFUSE_NONE);
    CHECK(arena_check(&battle_world, 0, &(Intent){ACT_MOVE, DIR_EAST, 1, 0}) == REFUSE_NONE);
}

void test_works(void)
{
    battle_open_field(false);
    Colony *c = &battle_world.colony[SIDE_COLONY];
    battle_loner(UNIT_ENGINEER);
    battle_order(ACT_BUILD, BUILD_TOWER);
    battle_turn();
    int at = arena_building_at(&battle_world, 7, 3);
    CHECK(at >= 0 && c->stored == 8 && c->goods[MAT_STONE - 1] == 1 && battle_world.buildings[at].work == 6 && battle_told(EV_BUILD_STARTED, 1));
    battle_order(ACT_BUILD, BUILD_FARM); /* another kind on the same cell */
    battle_turn();
    CHECK(battle_told(EV_INVALID, REFUSE_OCCUPIED));
    for (int i = 0; i < 2; i++) {
        battle_order(ACT_BUILD, BUILD_TOWER);
        battle_turn();
    }
    CHECK(battle_told(EV_BUILT, 1) && arena_count(&battle_world, SIDE_COLONY, BUILD_TOWER) == 1 && battle_world.buildings[at].hp >= 10);
    battle_order(ACT_BUILD, BUILD_TOWER);
    battle_turn();
    CHECK(battle_told(EV_INVALID, REFUSE_POOR)); /* the second level costs twice */

    /* the tower shoots who comes near, and a ruin frees the cell */
    Unit *foe = &battle_world.units[1];
    CHECK(foe->side == SIDE_RIVAL);
    foe->x = 9;
    foe->y = 3;
    battle_turn();
    CHECK(battle_told(EV_SHOT, 3) && foe->hp == foe->max_hp - 3);
    foe->x = 8;
    foe->attack = 99;
    battle_input.intents[1] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
    battle_turn();
    CHECK(battle_told(EV_RUINED, -1) && arena_building_at(&battle_world, 7, 3) < 0 && battle_world.tile[3][7] == TILE_FLOOR);

    battle_loner(UNIT_SOLDIER);
    c->stored = 50;
    battle_order(ACT_BUILD, BUILD_FENCE);
    battle_turn();
    CHECK(battle_told(EV_INVALID, REFUSE_CLASS));
}

void test_economy(void)
{
    battle_open_field(false);
    Colony *c = &battle_world.colony[SIDE_COLONY];
    battle_loner(UNIT_ENGINEER);
    c->stored = 100;
    battle_input.orders[SIDE_COLONY] = (ColonyOrder){.recruit = UNIT_SOLDIER, .research = TECH_CHEEKS + 1, .line = 4};
    battle_turn();
    CHECK(battle_told(EV_ORDER_REFUSED, REFUSE_NEEDS_BARRACKS) && battle_told(EV_ORDER_REFUSED, REFUSE_NEEDS_LAB));
    for (int i = 0; i < 3; i++) {
        battle_order(ACT_BUILD, BUILD_FARM);
        battle_input.orders[SIDE_COLONY].recruit = UNIT_WORKER;
        battle_turn();
    }
    CHECK(arena_population(&battle_world, SIDE_COLONY) == 6 && arena_population_max(&battle_world, SIDE_COLONY) == 9);
    int before = c->stored;
    for (int i = 0; i < 12; i++) {
        battle_turn();
    }
    CHECK(c->stored == before + 2 && c->stats.produced >= 2); /* one byte every 6 turns */
    c->stored = 0;
    while (battle_world.turn % UPKEEP_EVERY != UPKEEP_EVERY - 1) {
        c->stored = 0;
        battle_turn();
    }
    c->stored = 0;
    int hp = battle_world.units[2].hp;
    battle_turn();
    CHECK(battle_told(EV_HUNGRY, -1) && battle_world.units[2].hp == hp - 1);

    /* cargo from one rat to another, as far as it fits */
    Unit *u = battle_loner(UNIT_WORKER);
    Unit *carrier = &battle_world.units[2];
    CHECK(carrier->side == SIDE_COLONY);
    carrier->x = 7;
    carrier->y = 2;
    carrier->cargo_max = 10;
    carrier->cargo = 8;
    u->y = 2;
    u->cargo = 3;
    battle_order(ACT_DROP, 0);
    battle_turn();
    CHECK(battle_told(EV_GAVE, 2) && u->cargo == 1 && carrier->cargo == 10);
}

void test_faults(void)
{
    battle_open_field(true);
    Colony *c = &battle_world.colony[SIDE_COLONY];
    Unit *u = battle_loner(UNIT_ENGINEER);
    battle_input.faults[0] = FAULT_CORRUPT + 1;
    battle_input.leaks[0] = 5;
    battle_turn();
    int x = -1;
    int y = -1;
    for (int d = 0; d < DIR_COUNT; d++) {
        if (battle_world.tile[u->y + dir_dy(d)][u->x + dir_dx(d)] == TILE_CORRUPT) {
            x = u->x + dir_dx(d);
            y = u->y + dir_dy(d);
            battle_input.intents[0] = (Intent){ACT_REPAIR, d, 1, 0};
        }
    }
    CHECK(x >= 0 && c->debt == 5 && bot_budget(&battle_world, SIDE_COLONY) == BOT_STEP_BUDGET * 95 / 100);
    Intent clean = battle_input.intents[0];
    battle_turn();
    battle_input.intents[0] = clean;
    battle_turn();
    CHECK(battle_told(EV_CLEANED, -1) && battle_world.tile[y][x] == TILE_FLOOR);
    battle_input.faults[0] = FAULT_STUN + 1;
    battle_turn();
    battle_order(ACT_MOVE, 0);
    battle_turn();
    CHECK(battle_told(EV_INVALID, REFUSE_STUNNED));
    battle_order(ACT_MOVE, 0);
    battle_turn();
    CHECK(battle_told(EV_MOVED, -1));

    /* without them, the same mistakes cost nothing */
    battle_open_field(false);
    battle_input.faults[0] = FAULT_CORRUPT + 1;
    battle_input.leaks[0] = 9;
    battle_turn();
    CHECK(battle_world.colony[SIDE_COLONY].debt == 0 && !battle_told(EV_FAULT, -1));
}
