/* Fighters, pieces, vocations, the archive and the ways to win. */
#include "stage.h"
#include "test.h"
#include "materials_tests.h"

/* --- fighters ------------------------------------------------------------------------- */

void test_slinger(void)
{
    static const struct {
        int distance;
        bool wall, hits;
    } cases[] = {{1, false, true}, {3, false, true}, {4, false, false}, {3, true, false}};
    for (int i = 0; i < 4; i++) {
        Unit *u = stage_open(UNIT_SLINGER);
        Unit *foe = &world.units[stage_other()];
        u->x = 3;
        foe->x = 3 + cases[i].distance;
        foe->y = u->y;
        world.tile[u->y][4] = cases[i].wall ? TILE_WALL : TILE_FLOOR;
        int x;
        int y;
        CHECK(arena_aim(&world, u, DIR_EAST, &x, &y) == cases[i].hits);
        int hp = foe->hp;
        battle_act(ACT_ATTACK, DIR_EAST, 0);
        CHECK((foe->hp < hp) == cases[i].hits);
    }
}

/* --- pieces ------------------------------------------------------------------------------ */

static void order(ColonyOrder o)
{
    o.line = 1;
    input.orders[SIDE_COLONY] = o;
    stage_turn();
}

/* Turns until the bag is ready, with the pieces sorted or not. */
static int make_bag(bool sorted, int steps)
{
    stage_open(UNIT_WORKER);
    stage_raise(SIDE_COLONY, BUILD_WORKSHOP, 4, 6);
    order((ColonyOrder){.craft = ITEM_BAG});
    CHECK(stage_told(EV_CRAFT_STARTED) != NULL && battle_home()->goods[MAT_WOOD - 1] == 5);
    for (int t = 1; t < 60; t++) {
        order((ColonyOrder){.sorted = sorted, .sort_steps = steps});
        if (stage_told(EV_CRAFTED) != NULL) {
            CHECK(battle_home()->items[ITEM_BAG][sorted ? 1 : 0] == 1);
            return t;
        }
    }
    return 60;
}

void test_crafting(void)
{
    stage_open(UNIT_WORKER);
    order((ColonyOrder){.craft = ITEM_BAG});
    CHECK(stage_told(EV_ORDER_REFUSED)->value == REFUSE_NEEDS_WORKSHOP);
    int plain = make_bag(false, 0);
    CHECK(make_bag(true, 400) == plain);
    CHECK(make_bag(true, 2600) == plain + 5); /* sorting badly takes longer */

    Unit *u = &world.units[0];
    u->x = battle_home()->nest_x;
    u->y = battle_home()->nest_y + 1;
    battle_act(ACT_EQUIP, DIR_NORTH, ITEM_BLADE);
    CHECK(stage_refused(REFUSE_NO_ITEM));
    battle_act(ACT_EQUIP, DIR_NORTH, ITEM_BAG);
    CHECK(u->item == ITEM_BAG && u->cargo_max == 3 + item_effect(ITEM_BAG, 1) && battle_home()->items[ITEM_BAG][1] == 0);
    battle_home()->items[ITEM_LAMP][0] = 1;
    battle_act(ACT_EQUIP, DIR_NORTH, ITEM_LAMP);
    CHECK(u->item == ITEM_LAMP && u->cargo_max == 3 && battle_home()->items[ITEM_BAG][1] == 1); /* the bag goes back */
}

void test_piles(void)
{
    unsigned piles = 0;
    for (uint32_t seed = 1; seed < 4000; seed += 97) {
        for (int level = 1; level <= BUILD_LEVELS; level++) {
            const Job j = {.item = ITEM_BAG, .level = level, .seed = seed};
            int32_t p[CRAFT_PIECES_MAX];
            const int n = craft_pieces(&j, p);
            int falls = 0;
            for (int i = 0; i < n; i++) {
                CHECK(p[i] >= 1 && p[i] <= 99);
                falls += i > 0 && p[i - 1] > p[i];
            }
            Pile pile = craft_pile(&j);
            piles |= 1u << pile;
            CHECK(pile != PILE_NEARLY || (falls > 0 && falls <= n / 5));
            CHECK(pile != PILE_REVERSED || falls == n - 1);
        }
    }
    CHECK(piles == (1u << PILE_COUNT) - 1u);
}

/* --- vocations ------------------------------------------------------------------------------ */

void test_vocations(void)
{
    stage_open(UNIT_WORKER);
    order((ColonyOrder){.adopt = VOCATION_MASONS});
    const Price tower = arena_cost(&world, SIDE_COLONY, BUILD_TOWER);
    CHECK(battle_home()->vocation == VOCATION_MASONS && tower.of[MAT_STONE] == 3);
    CHECK(arena_price(&world, SIDE_COLONY, UNIT_WORKER) == 7 && arena_price(&world, SIDE_RIVAL, UNIT_WORKER) == 6);
    order((ColonyOrder){.adopt = VOCATION_MASONS});
    CHECK(stage_told(EV_ORDER_REFUSED) == NULL);
    order((ColonyOrder){.adopt = VOCATION_RAIDERS});
    CHECK(battle_home()->vocation == VOCATION_MASONS && stage_told(EV_ORDER_REFUSED)->value == REFUSE_LATE);

    stage_open(UNIT_WORKER);
    world.turn = VOCATION_UNTIL + 1;
    order((ColonyOrder){.adopt = VOCATION_MASONS});
    CHECK(battle_home()->vocation == VOCATION_NONE);

    Unit *u = stage_open(UNIT_WORKER);
    battle_home()->vocation = VOCATION_FORESTERS;
    battle_deposit(TILE_GROVE, 8, 7, 3);
    battle_act(ACT_GATHER, DIR_EAST, 0);
    CHECK(u->cargo == 2 && world.amount[3][7] == 6);
}

/* --- the archive ------------------------------------------------------------------------------- */

void test_archive(void)
{
    stage_open(UNIT_WORKER);
    CHECK(archive_size(&world, SIDE_COLONY) == ARENA_SHARED && archive_grab(&world, SIDE_COLONY, 1) == -1);
    stage_raise(SIDE_COLONY, BUILD_ARCHIVE, 4, 6);
    int a = archive_grab(&world, SIDE_COLONY, 100);
    int b = archive_grab(&world, SIDE_COLONY, 100);
    CHECK(a == ARENA_SHARED && b == a + 100 && archive_grab(&world, SIDE_COLONY, 100) == -1);
    CHECK(archive_holds(&world, SIDE_COLONY, b + 99) && !archive_holds(&world, SIDE_COLONY, b + 100));
    int due = arena_upkeep(&world, SIDE_COLONY);
    CHECK(archive_release(&world, SIDE_COLONY, a) && !archive_release(&world, SIDE_COLONY, a) && !archive_release(&world, SIDE_COLONY, b + 1));
    CHECK(arena_upkeep(&world, SIDE_COLONY) < due);
    CHECK(archive_grab(&world, SIDE_COLONY, 60) == a); /* the first hole where it fits */
}

/* --- the ways to win ------------------------------------------------------------------------------ */

void test_ways(void)
{
    stage_open(UNIT_WORKER);
    Building *m = stage_raise(SIDE_COLONY, BUILD_MONUMENT, 4, 6);
    stage_turn();
    CHECK(stage_told(EV_MONUMENT) != NULL && arena_monument_left(&world, SIDE_COLONY) == MONUMENT_HOLDS);
    m->kind = KIND_NONE; /* it falls... */
    world.tile[6][4] = TILE_FLOOR;
    stage_turn();
    CHECK(arena_monument_left(&world, SIDE_COLONY) == -1);
    *m = (Building){.kind = BUILD_MONUMENT, .side = SIDE_COLONY, .x = 4, .y = 6, .hp = 1, .level = 1};
    world.tile[6][4] = TILE_BUILDING;
    int turns = 0;
    while (world.outcome == OUTCOME_RUNNING) { /* ...and the count begins again */
        stage_turn();
        turns++;
    }
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_MONUMENT && turns == MONUMENT_HOLDS + 1);

    stage_open(UNIT_WORKER);
    for (int t = 0; t < TECH_COUNT; t++) {
        battle_home()->tech[t] = true;
    }
    battle_home()->stats.mastered = 1u << ITEM_BAG | 1u << ITEM_LAMP;
    stage_turn();
    CHECK(world.outcome == OUTCOME_RUNNING);
    battle_home()->stats.mastered |= 1u << ITEM_BOOTS;
    stage_turn();
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_KNOWLEDGE);

    stage_open(UNIT_WORKER);
    world.colony[SIDE_RIVAL].nest_hp = 0;
    stage_turn();
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_FORCE);
}
