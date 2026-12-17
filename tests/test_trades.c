#include "test.h"

#include <string.h>

#include "stage.h"

/* What thinking costs, and what each class of rat does that no other
 * does. */

/* --- thinking ---------------------------------------------------------------- */

/* Two rats want the same crumb: the one that thought less takes it, on
 * any turn of the rotation. */
static void test_first_to_act(void)
{
    for (int round = 0; round < 4; round++) {
        Unit *mine = stage_open(UNIT_WORKER);
        int foe = stage_other();
        world.turn = round;
        world.units[foe].x = 8;
        world.units[foe].y = 3;
        world.tile[3][7] = TILE_CRUMBS;
        world.amount[3][7] = 1;
        input.intents[0] = (Intent){ACT_GATHER, DIR_EAST, 1, 0};
        input.intents[foe] = (Intent){ACT_GATHER, DIR_WEST, 1, 0};
        input.steps[0] = round < 2 ? 100 : 900;
        input.steps[foe] = round < 2 ? 900 : 100;
        stage_turn();
        CHECK(mine->cargo == (round < 2) && world.units[foe].cargo == (round >= 2) && stage_told(EV_CONTESTED) != NULL);
    }
}

static void test_heat(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    const int all = arena_steps(&world, SIDE_COLONY);
    input.steps[0] = (uint16_t)(all / 20); /* a light program never heats */
    stage_turn();
    CHECK(u->heat == 0 && u->stunned == 0);
    int turns = 0;
    while (stage_told(EV_OVERHEATED) == NULL && turns < 10) {
        input.steps[0] = (uint16_t)(all / 2);
        stage_turn();
        turns++;
    }
    CHECK(turns == 3 && u->heat < HEAT_MAX && world.colony[SIDE_COLONY].stats.overheated == 1);
    input.intents[0] = (Intent){ACT_MOVE, DIR_EAST, 1, 0};
    stage_turn();
    CHECK(u->x == 6); /* it lost that turn */
    input.intents[0] = (Intent){ACT_MOVE, DIR_EAST, 1, 0};
    stage_turn();
    CHECK(u->x == 7);

    CHECK(arena_steps(&world, SIDE_COLONY) == ARENA_STEPS);
    world.colony[SIDE_COLONY].tech[TECH_CLOCK] = true;
    CHECK(arena_steps(&world, SIDE_COLONY) == ARENA_STEPS * 3 / 2);

    /* outside battles nothing of this exists */
    stage_open(UNIT_WORKER);
    world.goal_kind = GOAL_STORE;
    for (int i = 0; i < 5; i++) {
        input.steps[0] = (uint16_t)all;
        stage_turn();
    }
    CHECK(world.units[0].heat == 0 && stage_told(EV_OVERHEATED) == NULL);
}

/* --- trades -------------------------------------------------------------------- */

static void test_training(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    Colony *c = &world.colony[SIDE_COLONY];
    const int price = arena_train_price(UNIT_ENGINEER);
    CHECK(price > 0 && price < kind_facts(UNIT_ENGINEER)->cost);
    input.intents[0] = (Intent){ACT_TRAIN, DIR_EAST, 1, UNIT_ENGINEER};
    stage_turn();
    CHECK(stage_refused(REFUSE_NO_SCHOOL) && u->kind == UNIT_WORKER);

    u->x = c->nest_x + 1;
    u->y = c->nest_y;
    c->stored = price - 1;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_WEST, 1, UNIT_ENGINEER};
    stage_turn();
    CHECK(stage_refused(REFUSE_POOR));
    c->stored = price;
    u->hp--; /* a wound stays a wound */
    input.intents[0] = (Intent){ACT_TRAIN, DIR_WEST, 1, UNIT_ENGINEER};
    stage_turn();
    CHECK(stage_told(EV_TRAINED) != NULL && u->kind == UNIT_ENGINEER && c->stored == 0);
    CHECK(u->max_hp == kind_facts(UNIT_ENGINEER)->hp && u->hp == u->max_hp - 1 && u->cargo_max == kind_facts(UNIT_ENGINEER)->cargo);
    c->stored = 50;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_WEST, 1, UNIT_SCOUT};
    stage_turn();
    CHECK(stage_refused(REFUSE_CLASS)); /* only workers learn */

    /* fighting is learned at a barracks, and only once it is finished */
    u = stage_open(UNIT_WORKER);
    c->stored = 50;
    Building *b = stage_raise(SIDE_COLONY, BUILD_BARRACKS, 7, 3);
    b->work = 1;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_EAST, 1, UNIT_SOLDIER};
    stage_turn();
    CHECK(stage_refused(REFUSE_NO_SCHOOL));
    b->work = 0;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_EAST, 1, UNIT_SOLDIER};
    stage_turn();
    CHECK(u->kind == UNIT_SOLDIER && u->attack == kind_facts(UNIT_SOLDIER)->attack);
}

/* Beside a soldier of its side, a rat loses one less to every bite. */
static void test_shelter(void)
{
    for (int guarded = 0; guarded < 2; guarded++) {
        Unit *u = stage_open(UNIT_WORKER);
        Unit *foe = &world.units[stage_other()];
        foe->x = 7;
        foe->y = 3;
        foe->attack = 2;
        if (guarded) {
            CHECK(stage_join(SIDE_COLONY, UNIT_SOLDIER, 5, 3) != NULL);
        }
        input.intents[stage_other()] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
        stage_turn();
        CHECK(u->hp == u->max_hp - 2 + guarded);
    }
}

/* A tower sees a scout only when it is beside it. */
static void test_unnoticed(void)
{
    static const struct {
        Kind kind;
        int x;
        bool shot;
    } cases[] = {{UNIT_WORKER, 8, true}, {UNIT_SCOUT, 8, false}, {UNIT_SCOUT, 7, true}};
    for (int i = 0; i < 3; i++) {
        Unit *u = stage_open(cases[i].kind);
        stage_raise(SIDE_RIVAL, BUILD_TOWER, 6, 3);
        u->x = cases[i].x;
        stage_turn();
        CHECK((stage_told(EV_SHOT) != NULL) == cases[i].shot);
    }
}

static void test_engineer_price(void)
{
    int left[2];
    for (int i = 0; i < 2; i++) {
        stage_open(i == 0 ? UNIT_WORKER : UNIT_ENGINEER);
        world.colony[SIDE_COLONY].stored = 40;
        input.intents[0] = (Intent){ACT_BUILD, DIR_EAST, 1, BUILD_TOWER};
        stage_turn();
        CHECK(stage_told(EV_BUILD_STARTED) != NULL);
        left[i] = world.colony[SIDE_COLONY].stored;
    }
    CHECK(40 - left[0] == 5 && 40 - left[1] == 4);
}

/* Every work makes the next one of its kind dearer. */
static void test_price_grows(void)
{
    stage_open(UNIT_WORKER);
    const int first = arena_price(&world, SIDE_COLONY, BUILD_FARM);
    stage_raise(SIDE_COLONY, BUILD_FARM, 4, 6);
    const int second = arena_price(&world, SIDE_COLONY, BUILD_FARM);
    stage_raise(SIDE_COLONY, BUILD_FARM, 4, 8);
    CHECK(second > first && arena_price(&world, SIDE_COLONY, BUILD_FARM) > second);
    CHECK(arena_price(&world, SIDE_RIVAL, BUILD_FARM) == first);
    const int fence = arena_price(&world, SIDE_COLONY, BUILD_FENCE);
    stage_raise(SIDE_COLONY, BUILD_FENCE, 8, 8);
    CHECK(arena_price(&world, SIDE_COLONY, BUILD_FENCE) == fence);
}

static void test_medic_cools(void)
{
    Unit *u = stage_open(UNIT_MEDIC);
    Unit *hot = stage_join(SIDE_COLONY, UNIT_WORKER, 7, 3);
    CHECK(u != NULL && hot != NULL);
    hot->heat = 80;
    hot->hp--;
    input.intents[0] = (Intent){ACT_REPAIR, DIR_EAST, 1, 0};
    stage_turn();
    CHECK(hot->heat == 0 && hot->hp == hot->max_hp);
}

/* Every kind has its letter on the map, and no two share one. */
static void test_letters(void)
{
    for (int a = BUILD_STORE; a < KIND_END; a++) {
        bool real = kind_is_unit((Kind)a) || a < BUILD_END;
        CHECK(!real || kind_letter((Kind)a) != '?');
        CHECK(!kind_is_unit((Kind)a) || class_trait((Kind)a)[0] != 0);
        for (int b = a + 1; b < KIND_END && real; b++) {
            CHECK(kind_letter((Kind)a) != kind_letter((Kind)b) || kind_letter((Kind)b) == '?');
        }
    }
}

void test_trades(void)
{
    test_first_to_act();
    test_heat();
    test_training();
    test_shelter();
    test_unnoticed();
    test_engineer_price();
    test_price_grows();
    test_medic_cools();
    test_letters();
}
