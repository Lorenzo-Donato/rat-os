#include "test.h"

#include "stage.h"

/* What lies hidden: setting a trap, who sees it, what it does to whoever
 * steps on it, and taking it apart. */

static Colony *home(void)
{
    return &world.colony[SIDE_COLONY];
}

static void act(ActionKind kind, int dir, int what)
{
    input.intents[0] = (Intent){kind, dir, 1, what};
    stage_turn();
}

static void test_set_and_disarm(void)
{
    stage_open(UNIT_ENGINEER);
    world.goal_kind = GOAL_RIVAL;
    world.trap_count = 0; /* the stage keeps what earlier tests laid */
    home()->goods[MAT_SCRAP - 1] = 0;
    act(ACT_SET_TRAP, DIR_EAST, TRAP_SPIKE);
    CHECK(stage_refused(REFUSE_POOR) && world.trap_count == 0);

    home()->goods[MAT_SCRAP - 1] = trap_cost(TRAP_SPIKE) + 1;
    act(ACT_SET_TRAP, DIR_EAST, TRAP_SPIKE);
    const int at = arena_trap_at(&world, 7, 3);
    CHECK(at >= 0 && world.traps[at].kind == TRAP_SPIKE && stage_told(EV_TRAP_SET) != NULL);
    CHECK(home()->goods[MAT_SCRAP - 1] == 1 && arena_traps_set(&world, SIDE_COLONY) == 1);
    CHECK(arena_trap_seen(&world, SIDE_COLONY, 7, 3) == -TRAP_SPIKE); /* ours: negative */
    CHECK(arena_trap_seen(&world, SIDE_RIVAL, 7, 3) == 0);            /* hidden from the rival */

    act(ACT_SET_TRAP, DIR_EAST, TRAP_GLUE);
    CHECK(stage_refused(REFUSE_OCCUPIED)); /* the cell is taken */

    act(ACT_DISARM, DIR_EAST, 0);
    const ArenaEvent *ev = stage_told(EV_DISARMED);
    CHECK(ev != NULL && ev->value == 0 && arena_trap_at(&world, 7, 3) < 0); /* an engineer never slips */
    CHECK(home()->goods[MAT_SCRAP - 1] == 2 && arena_traps_set(&world, SIDE_COLONY) == 0);

    act(ACT_DISARM, DIR_EAST, 0);
    CHECK(stage_refused(REFUSE_NO_TRAP));
}

static void test_spring(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    CHECK(traps_place(&world, 7, 3)); /* the scenario's glue, known from the start */
    CHECK(arena_trap_seen(&world, SIDE_COLONY, 7, 3) == TRAP_GLUE);
    act(ACT_MOVE, DIR_EAST, 0);
    const ArenaEvent *ev = stage_told(EV_SPRUNG);
    CHECK(ev != NULL && ev->other == TRAP_GLUE && u->stunned > 0);
}

void test_traps(void)
{
    test_set_and_disarm();
    test_spring();
}
