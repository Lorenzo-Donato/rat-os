#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/match_save.h"
#include "arena/run_code.h"
#include "arena/tasks_parts.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "stage.h"

/* The tasks that came after the first six, one rule at a time, and the
 * order in which all of them come. */

static Match match; /* large */
static BotProgram bot;
static BotProgram foe;

static MatchStart start_of(uint32_t seed)
{
    return (MatchStart){.setup = {.size = 12, .run = true, .luck = seed}, .seed = seed,
                        .slips = level_rules(LEVEL_INTERMEDIATE)->slips, .rival = 0};
}

/* An empty field with a task of three marks at (6,3), (8,3) and (6,5). */
static RunSide *stage_task(Task t)
{
    static const int xs[] = {6, 8, 6};
    static const int ys[] = {3, 3, 5};
    static const int values[] = {30, 12, 25};
    stage_open(UNIT_WORKER);
    world.run = true;
    t.prize = 10;
    for (int i = 0; i < t.marks; i++) {
        t.x[i] = xs[i];
        t.y[i] = ys[i];
        t.value[i] = values[i];
    }
    world.task = t;
    return &world.colony[SIDE_COLONY].run;
}

static void press(int unit)
{
    input.intents[unit].kind = ACT_PRESS;
}

static void test_pair(void)
{
    const Task pair = {.kind = TASK_PAIR, .marks = 3, .goods = 42};
    int of;
    RunSide *us = stage_task(pair);
    const int other = (int)(stage_join(SIDE_COLONY, UNIT_WORKER, 8, 3) - world.units);
    const int third = (int)(stage_join(SIDE_COLONY, UNIT_WORKER, 6, 5) - world.units);
    CHECK(task_progress(&world, SIDE_COLONY, &of) == 0 && of == 2);
    press(0); /* alone */
    stage_turn();
    CHECK(us->slips == 1 && us->solved == 0 && stage_told(EV_SLIP) != NULL && stage_told(EV_SLIP)->value == SLIP_ALONE);
    press(0); /* 30 + 25 */
    press(third);
    stage_turn();
    CHECK(us->slips == 3 && stage_told(EV_SLIP)->value == SLIP_SUM);
    press(0); /* the right two, and one too many */
    press(other);
    press(third);
    stage_turn();
    CHECK(us->solved == 0 && us->slips == 6);
    press(0);
    press(other);
    stage_turn();
    CHECK(us->solved == world.turn && us->seals == 1 && stage_told(EV_SOLVED) != NULL);
    CHECK(task_lit(&world, SIDE_COLONY, 2)); /* solved, there is nothing left to do */
}

static void test_watch(void)
{
    const Task watch = {.kind = TASK_WATCH, .marks = 2, .goods = 3};
    int of;
    RunSide *us = stage_task(watch);
    const int other = (int)(stage_join(SIDE_COLONY, UNIT_WORKER, 8, 3) - world.units);
    press(0); /* there is nothing to press */
    stage_turn();
    CHECK(stage_refused(REFUSE_NO_MARK));
    stage_turn();
    CHECK(task_progress(&world, SIDE_COLONY, &of) == 2 && of == 3 && us->solved == 0);
    input.intents[other] = (Intent){.kind = ACT_MOVE, .dir = DIR_EAST};
    stage_turn(); /* one leaves, and only its mark starts again */
    CHECK(us->solved == 0 && us->lit[0] == 3 && us->lit[1] == 0);
    input.intents[other] = (Intent){.kind = ACT_MOVE, .dir = DIR_WEST};
    stage_turn();
    stage_turn();
    CHECK(us->solved == 0 && task_progress(&world, SIDE_COLONY, &of) == 2);
    stage_turn();
    CHECK(us->solved == world.turn);
}

static void build_fence(int dir)
{
    input.intents[0] = (Intent){.kind = ACT_BUILD, .dir = dir, .what = BUILD_FENCE};
}

static void test_module(void)
{
    const Task proof = {.kind = TASK_MODULE, .every = 4, .rest = 1, .goods = MODULE_USES};
    int of;
    RunSide *us = stage_task(proof);
    Colony *c = &world.colony[SIDE_COLONY];
    c->stored = 100;
    c->goods[0] = c->goods[1] = c->goods[2] = 50;
    CHECK(task_module(&world, SIDE_COLONY) == MOD_NONE);
    us->modules = MODULE_BIT(MOD_WALLS) | MODULE_BIT(MOD_TUNNELS);
    us->took[1] = MOD_WALLS;
    us->took[3] = MOD_TUNNELS; /* of a round still to come */
    world.round = 2;           /* in which it took bytes */
    CHECK(task_module(&world, SIDE_COLONY) == MOD_WALLS);
    CHECK(task_progress(&world, SIDE_COLONY, &of) == 0 && of == MODULE_USES);
    while (world.turn % 4 != 0) {
        stage_turn();
    }
    build_fence(DIR_EAST);
    stage_turn();
    CHECK(world.turn % 4 == 1 && us->lit[0] == 1 && stage_told(EV_PROOF) != NULL);
    input.intents[0] = (Intent){.kind = ACT_BUILD, .dir = DIR_WEST, .what = BUILD_FARM};
    stage_turn(); /* that is not of the module */
    CHECK(us->lit[0] == 1 && us->slips == 0);
    build_fence(DIR_SOUTH);
    stage_turn();
    CHECK(us->lit[0] == 0 && us->slips == 1 && stage_told(EV_SLIP) != NULL && stage_told(EV_SLIP)->value == SLIP_MODULE);
    for (int uses = 1; uses <= MODULE_USES; uses++) {
        while (world.turn % 4 != 0) {
            stage_turn();
        }
        build_fence(uses == 1 ? DIR_NORTH : DIR_SOUTH);
        stage_turn();
    }
    CHECK(us->solved == world.turn && us->seals == 1);
    build_fence(DIR_SOUTH);
    stage_turn(); /* solved: the module is the colony's again */
    CHECK(us->slips == 1);
}

/* What the game writes for each module solves the task that asks for it. */
static void test_module_programs(void)
{
    const Programs programs = {.colony = &bot, .rival = &foe};
    for (int m = MOD_NONE; m < MOD_COUNT; m++) {
        int solved = 0;
        for (uint32_t seed = 1; seed <= 4; seed++) {
            const MatchStart s = start_of(seed);
            match_restart(&match, &s, 0);
            Arena *a = &match.arena;
            RunSide *us = &a->colony[SIDE_COLONY].run;
            a->round = 0;
            us->offer[0] = m;
            CHECK(run_pick(a, SIDE_COLONY, m == MOD_NONE ? CARD_BYTES : 1) || m == MOD_NONE);
            a->round = 1; /* as if the first had gone by */
            us->took[1] = m;
            a->task = (Task){.kind = TASK_MODULE, .every = 4, .rest = (int)(seed % 4), .goods = MODULE_USES, .prize = 10};
            bot_free(&bot);
            bot_free(&foe);
            run_rival_adapt(&bot, 1, a, SIDE_COLONY, PART_SOLVES);
            CHECK(bot.ok);
            while (a->turn < a->round_every - 1 && us->solved == 0) {
                match_play_turn(&match, &programs);
            }
            solved += us->solved > 0;
        }
        if (solved < 3) {
            printf("  %s: %d of 4\n", module_name((Module)m), solved);
        }
        CHECK(solved >= 3);
    }
}

/* An ally keeps its hands off the module that is being asked for. */
static void test_spared(void)
{
    static char text[WT_FILE_MAX];
    static char whole[WT_FILE_MAX];
    stage_task((Task){.kind = TASK_MODULE, .every = 4, .rest = 1, .goods = MODULE_USES});
    world.round = 1;
    world.colony[SIDE_COLONY].run.took[1] = MOD_INNS;
    module_code_for(&world, SIDE_COLONY, MOD_INNS, PART_SPARES, text, sizeof text);
    CHECK(strstr(text, "    if (task_open()) { return; }\n") != NULL);
    module_code_for(&world, SIDE_COLONY, MOD_INNS, PART_SOLVES, text, sizeof text);
    CHECK(strstr(text, "    if (task_open() && turn() % 4 != 1) { return; }\n") != NULL);
    module_code(MOD_INNS, CODE_WHOLE, whole, sizeof whole);
    module_code_for(&world, SIDE_COLONY, MOD_INNS, PART_IGNORES, text, sizeof text);
    CHECK(strcmp(text, whole) == 0);
    module_code(MOD_WALLS, CODE_WHOLE, whole, sizeof whole);
    module_code_for(&world, SIDE_COLONY, MOD_WALLS, PART_SOLVES, text, sizeof text);
    CHECK(strcmp(text, whole) == 0);
}

static void test_draws(void)
{
    int came[TASK_KINDS] = {0};
    for (uint32_t seed = 1; seed <= 200; seed++) {
        const MatchStart s = start_of(seed);
        TaskKind before = TASK_NONE;
        arena_generate(&world, &s.setup, s.seed);
        for (world.round = 0; world.round < RUN_ROUNDS; world.round++) {
            task_draw(&world);
            const Task *t = &world.task;
            CHECK(t->kind != before && t->prize > 0);
            CHECK(t->kind != TASK_MODULE || (world.round > 0 && world.round <= RUN_OFFERS && t->every > 1 && t->marks == 0));
            CHECK(t->kind != TASK_WATCH || (t->marks >= 2 && t->goods >= WATCH_TURNS));
            int of;
            CHECK(t->kind != TASK_PAIR || (task_progress(&world, SIDE_COLONY, &of) == 0 && of == 2 && t->marks >= 4));
            came[t->kind]++;
            before = t->kind;
        }
    }
    for (int k = TASK_NONE + 1; k < TASK_KINDS; k++) {
        CHECK(came[k] >= 40); /* of 1000 */
    }
}

/* A run saved when there were six kinds goes on with the tasks it had. */
static void test_older_runs(void)
{
    static const TaskKind had[] = {TASK_SEQUENCE, TASK_RAIN, TASK_CLOCK, TASK_SUPPLY}; /* seed 7, in that version */
    static char kept[1 << 20];
    static Match again;
    const Programs programs = {.colony = &bot, .rival = &foe};
    for (int six = 0; six < 2; six++) {
        MatchStart s = start_of(7);
        s.setup.six_kinds = six == 1;
        bot_free(&bot);
        bot_free(&foe);
        match_restart(&match, &s, 0);
        while (match.arena.turn < 130) {
            CHECK(six == 0 || match.arena.task.kind == had[match.arena.round]);
            match_play_turn(&match, &programs);
        }
        CHECK(match_save(&match, kept, sizeof kept) < sizeof kept);
        CHECK(strstr(kept, six == 1 ? "map battle 7 12 0 0 0 0 1 7 " : "map battle 7 12 0 0 0 0 2 7 ") != NULL);
        CHECK(match_load(&again, kept, NULL, NULL) && again.start.setup.six_kinds == (six == 1));
        CHECK(arena_hash(&again.arena) == arena_hash(&match.arena) && again.arena.task.kind == match.arena.task.kind);
    }
}

void test_tasks(void)
{
    bot_init(&bot);
    bot_init(&foe);
    test_pair();
    test_watch();
    test_module();
    test_spared();
    test_draws();
    test_module_programs();
    test_older_runs();
    bot_free(&bot);
    bot_free(&foe);
}
