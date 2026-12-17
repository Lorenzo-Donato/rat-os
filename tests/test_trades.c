#include "test.h"

#include <string.h>

#include "arena/rules.h"

/* What thinking costs, and what each class of rat does that no other
 * does. */

static Arena world;
static ArenaLog events;
static TurnInput input;

static const ArenaEvent *told(EventKind kind)
{
    for (int i = 0; i < events.count; i++) {
        if (events.events[i].kind == kind) {
            return &events.events[i];
        }
    }
    return NULL;
}

static bool refused(ArenaRefusal why)
{
    const ArenaEvent *ev = told(EV_INVALID);
    return ev != NULL && ev->value == (int)why;
}

static void turn(void)
{
    arena_resolve_turn(&world, &input, &events);
    memset(&input, 0, sizeof input);
}

/* Nothing but floor and the nests, with one rat of each side: the first
 * at (6,3), the other at (6,8). */
static Unit *open_field(Kind kind)
{
    arena_generate(&world, &(BattleSetup){.size = 12}, 5);
    for (int y = 1; y < world.h - 1; y++) {
        for (int x = 1; x < world.w - 1; x++) {
            world.tile[y][x] = world.tile[y][x] == TILE_NEST ? TILE_NEST : TILE_FLOOR;
            world.amount[y][x] = 0;
        }
    }
    world.bug_max = 0;
    world.crumbs = 0;
    bool placed[COLONIES] = {false, false};
    for (int i = 0; i < world.unit_count; i++) {
        Unit *u = &world.units[i];
        u->alive = side_is_colony(u->side) && !placed[u->side];
        if (u->alive) {
            placed[u->side] = true;
            u->x = 6;
            u->y = u->side == SIDE_COLONY ? 3 : 8;
        }
    }
    memset(&input, 0, sizeof input);
    Unit *u = &world.units[0];
    u->kind = kind;
    u->cargo_max = kind_facts(kind)->cargo;
    u->attack = kind_facts(kind)->attack;
    u->hp = u->max_hp = kind_facts(kind)->hp;
    return u;
}

/* The rival's one, as an index. */
static int other(void)
{
    for (int i = 0; i < world.unit_count; i++) {
        if (world.units[i].alive && world.units[i].side == SIDE_RIVAL) {
            return i;
        }
    }
    return -1;
}

/* One more rat for a side. */
static Unit *join(Side side, Kind kind, int x, int y)
{
    for (int i = 0; i < world.unit_count; i++) {
        Unit *u = &world.units[i];
        if (!u->alive && u->side == side) {
            u->alive = true;
            u->kind = kind;
            u->x = x;
            u->y = y;
            u->hp = u->max_hp = kind_facts(kind)->hp;
            u->attack = kind_facts(kind)->attack;
            return u;
        }
    }
    return NULL;
}

static Building *raise(Side side, Kind kind, int x, int y)
{
    Building *b = &world.buildings[world.building_count++];
    *b = (Building){.kind = kind, .side = side, .x = x, .y = y, .hp = kind_facts(kind)->hp, .level = 1};
    world.tile[y][x] = TILE_BUILDING;
    return b;
}

/* --- thinking ---------------------------------------------------------------- */

/* Two rats want the same crumb: the one that thought less takes it, on
 * any turn of the rotation. */
static void test_first_to_act(void)
{
    for (int round = 0; round < 4; round++) {
        Unit *mine = open_field(UNIT_WORKER);
        int foe = other();
        world.turn = round;
        world.units[foe].x = 8;
        world.units[foe].y = 3;
        world.tile[3][7] = TILE_CRUMBS;
        world.amount[3][7] = 1;
        input.intents[0] = (Intent){ACT_GATHER, DIR_EAST, 1, 0};
        input.intents[foe] = (Intent){ACT_GATHER, DIR_WEST, 1, 0};
        input.steps[0] = round < 2 ? 100 : 900;
        input.steps[foe] = round < 2 ? 900 : 100;
        turn();
        CHECK(mine->cargo == (round < 2) && world.units[foe].cargo == (round >= 2) && told(EV_CONTESTED) != NULL);
    }
}

static void test_heat(void)
{
    Unit *u = open_field(UNIT_WORKER);
    const int all = arena_steps(&world, SIDE_COLONY);
    input.steps[0] = (uint16_t)(all / 20); /* a light program never heats */
    turn();
    CHECK(u->heat == 0 && u->stunned == 0);
    int turns = 0;
    while (told(EV_OVERHEATED) == NULL && turns < 10) {
        input.steps[0] = (uint16_t)(all / 2);
        turn();
        turns++;
    }
    CHECK(turns == 3 && u->heat < HEAT_MAX && world.colony[SIDE_COLONY].stats.overheated == 1);
    input.intents[0] = (Intent){ACT_MOVE, DIR_EAST, 1, 0};
    turn();
    CHECK(u->x == 6); /* it lost that turn */
    input.intents[0] = (Intent){ACT_MOVE, DIR_EAST, 1, 0};
    turn();
    CHECK(u->x == 7);

    CHECK(arena_steps(&world, SIDE_COLONY) == ARENA_STEPS);
    world.colony[SIDE_COLONY].tech[TECH_CLOCK] = true;
    CHECK(arena_steps(&world, SIDE_COLONY) == ARENA_STEPS * 3 / 2);

    /* outside battles nothing of this exists */
    open_field(UNIT_WORKER);
    world.goal_kind = GOAL_STORE;
    for (int i = 0; i < 5; i++) {
        input.steps[0] = (uint16_t)all;
        turn();
    }
    CHECK(world.units[0].heat == 0 && told(EV_OVERHEATED) == NULL);
}

/* --- trades -------------------------------------------------------------------- */

static void test_training(void)
{
    Unit *u = open_field(UNIT_WORKER);
    Colony *c = &world.colony[SIDE_COLONY];
    const int price = arena_train_price(UNIT_ENGINEER);
    CHECK(price > 0 && price < kind_facts(UNIT_ENGINEER)->cost);
    input.intents[0] = (Intent){ACT_TRAIN, DIR_EAST, 1, UNIT_ENGINEER};
    turn();
    CHECK(refused(REFUSE_NO_SCHOOL) && u->kind == UNIT_WORKER);

    u->x = c->nest_x + 1;
    u->y = c->nest_y;
    c->stored = price - 1;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_WEST, 1, UNIT_ENGINEER};
    turn();
    CHECK(refused(REFUSE_POOR));
    c->stored = price;
    u->hp--; /* a wound stays a wound */
    input.intents[0] = (Intent){ACT_TRAIN, DIR_WEST, 1, UNIT_ENGINEER};
    turn();
    CHECK(told(EV_TRAINED) != NULL && u->kind == UNIT_ENGINEER && c->stored == 0);
    CHECK(u->max_hp == kind_facts(UNIT_ENGINEER)->hp && u->hp == u->max_hp - 1 && u->cargo_max == kind_facts(UNIT_ENGINEER)->cargo);
    c->stored = 50;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_WEST, 1, UNIT_SCOUT};
    turn();
    CHECK(refused(REFUSE_CLASS)); /* only workers learn */

    /* fighting is learned at a barracks, and only once it is finished */
    u = open_field(UNIT_WORKER);
    c->stored = 50;
    Building *b = raise(SIDE_COLONY, BUILD_BARRACKS, 7, 3);
    b->work = 1;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_EAST, 1, UNIT_SOLDIER};
    turn();
    CHECK(refused(REFUSE_NO_SCHOOL));
    b->work = 0;
    input.intents[0] = (Intent){ACT_TRAIN, DIR_EAST, 1, UNIT_SOLDIER};
    turn();
    CHECK(u->kind == UNIT_SOLDIER && u->attack == kind_facts(UNIT_SOLDIER)->attack);
}

/* Beside a soldier of its side, a rat loses one less to every bite. */
static void test_shelter(void)
{
    for (int guarded = 0; guarded < 2; guarded++) {
        Unit *u = open_field(UNIT_WORKER);
        Unit *foe = &world.units[other()];
        foe->x = 7;
        foe->y = 3;
        foe->attack = 2;
        if (guarded) {
            CHECK(join(SIDE_COLONY, UNIT_SOLDIER, 5, 3) != NULL);
        }
        input.intents[other()] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
        turn();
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
        Unit *u = open_field(cases[i].kind);
        raise(SIDE_RIVAL, BUILD_TOWER, 6, 3);
        u->x = cases[i].x;
        turn();
        CHECK((told(EV_SHOT) != NULL) == cases[i].shot);
    }
}

static void test_engineer_price(void)
{
    int left[2];
    for (int i = 0; i < 2; i++) {
        open_field(i == 0 ? UNIT_WORKER : UNIT_ENGINEER);
        world.colony[SIDE_COLONY].stored = 40;
        input.intents[0] = (Intent){ACT_BUILD, DIR_EAST, 1, BUILD_TOWER};
        turn();
        CHECK(told(EV_BUILD_STARTED) != NULL);
        left[i] = world.colony[SIDE_COLONY].stored;
    }
    CHECK(40 - left[0] == 10 && 40 - left[1] == 8);
}

/* Every work makes the next one of its kind dearer. */
static void test_price_grows(void)
{
    open_field(UNIT_WORKER);
    const int first = arena_price(&world, SIDE_COLONY, BUILD_FARM);
    raise(SIDE_COLONY, BUILD_FARM, 4, 6);
    const int second = arena_price(&world, SIDE_COLONY, BUILD_FARM);
    raise(SIDE_COLONY, BUILD_FARM, 4, 8);
    CHECK(second > first && arena_price(&world, SIDE_COLONY, BUILD_FARM) > second);
    CHECK(arena_price(&world, SIDE_RIVAL, BUILD_FARM) == first);
    const int fence = arena_price(&world, SIDE_COLONY, BUILD_FENCE);
    raise(SIDE_COLONY, BUILD_FENCE, 8, 8);
    CHECK(arena_price(&world, SIDE_COLONY, BUILD_FENCE) == fence);
}

static void test_medic_cools(void)
{
    Unit *u = open_field(UNIT_MEDIC);
    Unit *hot = join(SIDE_COLONY, UNIT_WORKER, 7, 3);
    CHECK(u != NULL && hot != NULL);
    hot->heat = 80;
    hot->hp--;
    input.intents[0] = (Intent){ACT_REPAIR, DIR_EAST, 1, 0};
    turn();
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
