#include "test.h"

#include <stdio.h>
#include <string.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "battle/difficulty.h"
#include "stage.h"

/* What lies on the ground and what rats wear: where it comes from, who
 * knows of it, who takes it and what it does for them. */

static BotProgram bot;
static BotReport reports[ARENA_MAX_UNITS];
static BotReport mind;

static Colony *home(void)
{
    return &world.colony[SIDE_COLONY];
}

static void act(ActionKind kind, int dir, int what)
{
    input.intents[0] = (Intent){kind, dir, 1, what};
    stage_turn();
}

static void write_bot(const char *code)
{
    Worktree wt;
    wt_init(&wt);
    CHECK(wt_write(&wt, "bot.c", code) == WT_OK);
    bot_free(&bot);
    CHECK(bot_build(&bot, &wt));
    wt_free(&wt);
}

/* The program decides for the first rat and its colony; input is ready. */
static void think(void)
{
    memset(&input, 0, sizeof input);
    bot_plan(&bot, &world, SIDE_COLONY, EVERY_PILOT, &events, &input, reports, &mind);
}

/* --- on the map --------------------------------------------------------------- */

static bool has_twin(const Arena *a, const Find *f)
{
    const int i = arena_find_at(a, a->w - 1 - f->x, a->h - 1 - f->y);
    return i >= 0 && a->finds[i].item == f->item && a->finds[i].quality == f->quality;
}

static void test_scatter(void)
{
    static const int sizes[] = {12, 32, 64};
    unsigned items = 0;
    unsigned grades = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        for (int s = 0; s < 3; s++) {
            const BattleSetup setup = {.size = sizes[s], .terrain = (Terrain)(seed % TERRAIN_COUNT), .pace = PACE_NORMAL};
            static bool reached[ARENA_MAX_H][ARENA_MAX_W];
            arena_generate(&world, &setup, seed);
            arena_flood(&world, reached);
            CHECK(world.find_count >= 2 && world.find_count % 2 == 0);
            for (int i = 0; i < world.find_count; i++) {
                const Find *f = &world.finds[i];
                CHECK(has_twin(&world, f) && world.tile[f->y][f->x] == TILE_FLOOR && reached[f->y][f->x]);
                CHECK(arena_nest_at(&world, f->x, f->y) == COLONIES && arena_find_at(&world, f->x, f->y) == i);
                items |= 1u << f->item;
                grades |= 1u << f->quality;
            }
        }
    }
    CHECK(items == ((1u << ITEM_COUNT) - 1u) - 1u && grades == (1u << QUALITIES) - 1u); /* every one turns up */
}

/* --- taking ------------------------------------------------------------------- */

static void test_take(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    CHECK(gear_place(&world, ITEM_BAG, 2, 6, 3) && !gear_place(&world, ITEM_LAMP, 0, 6, 3)); /* one to a cell */
    stage_turn();
    CHECK(u->item == ITEM_NONE && world.find_count == 1); /* nobody asked for it */
    input.takes[0] = 1;
    act(ACT_MOVE, DIR_EAST, 0); /* taking it is not the turn's action */
    CHECK(u->item == ITEM_BAG && u->quality == 2 && u->x == 7 && u->cargo_max == 3 + item_effect(ITEM_BAG, 2));
    CHECK(stage_told(EV_TOOK)->other == ITEM_BAG && stage_told(EV_TOOK)->value == 2 && world.find_count == 0);

    u->cargo = u->cargo_max;
    CHECK(gear_place(&world, ITEM_FLASK, 1, 7, 3));
    input.takes[0] = 1;
    stage_turn();
    CHECK(u->item == ITEM_FLASK && u->cargo_max == 2 && u->cargo == 2); /* bulky, and what does not fit is lost */
    CHECK(arena_breath_max(u) == kind_facts(UNIT_WORKER)->breath + item_effect(ITEM_FLASK, 1));
    CHECK(world.find_count == 1 && world.finds[0].item == ITEM_BAG && world.finds[0].quality == 2); /* left in its place */

    u = stage_open(UNIT_SOLDIER);
    gear_place(&world, ITEM_FAN, 0, 6, 3);
    input.takes[0] = 1;
    stage_turn();
    CHECK(u->item == ITEM_FAN && u->cargo_max == 0); /* no load, nothing to lose */
}

/* Without on_item the game's own table answers. */
static void test_table(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    write_bot("void on_turn_started(void) { stay(); }\n");
    CHECK(!gear_wants(&world, 0));
    gear_place(&world, ITEM_FAN, 3, 6, 3);
    think();
    CHECK(input.takes[0] == 0); /* of no use to a worker, however fine */
    world.find_count = 0;
    gear_place(&world, ITEM_BAG, 0, 6, 3);
    think();
    CHECK(input.takes[0] == 1 && (reports[0].missed & 1u << CB_ITEM) != 0);
    u->item = ITEM_BAG;
    think();
    CHECK(input.takes[0] == 0); /* the same: not worth the trouble */
    for (int k = UNIT_WORKER; k < KIND_END; k++) {
        int most = 0;
        for (int i = ITEM_NONE + 1; i < ITEM_COUNT; i++) {
            CHECK(gear_suits((Kind)k, (Item)i, 1) >= gear_suits((Kind)k, (Item)i, 0));
            most = gear_suits((Kind)k, (Item)i, 0) > most ? gear_suits((Kind)k, (Item)i, 0) : most;
        }
        CHECK(most > 0); /* there is something for everybody */
        CHECK(kind_facts((Kind)k)->cargo > 0 || gear_suits((Kind)k, ITEM_BAG, 3) == 0);
    }
    CHECK(gear_suits(BUILD_FARM, ITEM_BAG, 0) == 0 && gear_suits(UNIT_WORKER, (Item)99, 0) == 0);
}

/* --- the program's own note ------------------------------------------------------ */

static void test_note(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    gear_place(&world, ITEM_FAN, 2, 6, 3);
    write_bot("int on_item(int item, int grade) {\n"
              "    move(WEST);\n"
              "    if (item == FAN) { return grade; }\n"
              "    if (item == BAG) { return 2; }\n"
              "    return -1;\n"
              "}\n"
              "void on_turn_started(void) { move(EAST); }\n");
    think();
    CHECK(input.takes[0] == 1 && (reports[0].heard & 1u << CB_ITEM) != 0);
    CHECK(input.intents[0].kind == ACT_MOVE && input.intents[0].dir == DIR_EAST); /* a note is not the place to act */
    u->item = ITEM_BAG;
    think();
    CHECK(input.takes[0] == 0); /* a tie leaves things as they are */
    u->item = ITEM_LAMP;
    think();
    CHECK(input.takes[0] == 1);
    world.finds[0].item = ITEM_BOOTS;
    u->item = ITEM_NONE;
    think();
    CHECK(input.takes[0] == 0); /* below nothing at all */
    u->x = 8;
    think();
    CHECK((reports[0].heard & 1u << CB_ITEM) == 0); /* nothing there, nothing asked */

    u->x = 6;
    write_bot("int on_item(int item, int grade) { int zero = 0; return grade / zero; }\nvoid on_turn_started(void) { move(EAST); }\n");
    think();
    CHECK(reports[0].failed && input.takes[0] == 0 && input.faults[0] != 0);
}

/* --- from the dead, and from hand to hand -------------------------------------------- */

static void test_fall(void)
{
    Unit *u = stage_open(UNIT_SOLDIER);
    const int other = stage_other();
    Unit *foe = &world.units[other];
    foe->x = 7;
    foe->y = 3;
    foe->hp = 1;
    foe->item = ITEM_LAMP;
    foe->quality = 3;
    gear_place(&world, ITEM_BOOTS, 0, 7, 3); /* the cell is taken: it falls beside it */
    act(ACT_ATTACK, DIR_EAST, 0);
    CHECK(!foe->alive && foe->item == ITEM_NONE && world.find_count == 2);
    const ArenaEvent *ev = stage_told(EV_FELL);
    CHECK(ev != NULL && ev->other == ITEM_LAMP && ev->value == 3 && arena_find_at(&world, ev->x, ev->y) == 1);
    CHECK(u->alive && (ev->x != 7 || ev->y != 3));
}

static void test_hand(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    act(ACT_HAND, DIR_EAST, 0);
    CHECK(stage_refused(REFUSE_BARE));
    u->item = ITEM_BLADE;
    u->quality = 2;
    act(ACT_HAND, DIR_EAST, 0);
    CHECK(stage_refused(REFUSE_NOBODY_THERE) && u->item == ITEM_BLADE);

    Unit *mate = stage_join(SIDE_COLONY, UNIT_SOLDIER, 7, 3);
    mate->item = ITEM_BAG;
    mate->quality = 1;
    act(ACT_HAND, DIR_EAST, 0);
    CHECK(mate->item == ITEM_BLADE && mate->quality == 2 && u->item == ITEM_BAG && u->quality == 1);
    CHECK(u->cargo_max == 3 + item_effect(ITEM_BAG, 1) && stage_told(EV_HANDED)->other == ITEM_BLADE);

    u->x = home()->nest_x;
    u->y = home()->nest_y + 1;
    act(ACT_HAND, DIR_NORTH, 0);
    CHECK(u->item == ITEM_NONE && u->cargo_max == 3 && home()->items[ITEM_BAG][1] == 1);
    CHECK(arena_best_item(&world, SIDE_COLONY, ITEM_BAG) == 1 && arena_best_item(&world, SIDE_COLONY, ITEM_FAN) == -1);

    Unit *foe = &world.units[stage_other()];
    foe->x = u->x;
    foe->y = u->y + 1;
    u->item = ITEM_FAN;
    act(ACT_HAND, DIR_SOUTH, 0);
    CHECK(stage_refused(REFUSE_NOBODY_THERE) && foe->item == ITEM_NONE); /* not to a rival */
}

/* --- what each one does, and where it comes from ---------------------------------------- */

static void test_effects(void)
{
    Unit *u = stage_open(UNIT_SCOUT);
    u->heat = 90;
    stage_turn();
    const int plain = 90 - u->heat;
    u->heat = 90;
    u->item = ITEM_FAN;
    stage_turn();
    CHECK(90 - u->heat == plain + item_effect(ITEM_FAN, 0));

    write_bot("void on_turn_started(void) { remember(memory_slots() - 1, 7); printf(\"%d\", recall(8)); }\n");
    think();
    CHECK(reports[0].failed); /* there is no place 8 */
    u->item = ITEM_NOTES;
    u->quality = 1;
    think();
    CHECK(!reports[0].failed && arena_memory(u) == 16 && u->memory[15] == 7);
    u->item = ITEM_LAMP;
    gear_fit(&world, u);
    CHECK(arena_memory(u) == ARENA_MEMORY && u->memory[15] == 0); /* gone with the notebook */

    stage_raise(SIDE_COLONY, BUILD_WORKSHOP, 3, 3);
    input.orders[SIDE_COLONY].craft = ITEM_FLASK;
    stage_turn();
    CHECK(stage_told(EV_ORDER_REFUSED)->value == REFUSE_BAD_KIND); /* never made, only found */
    for (int i = ITEM_NONE + 1; i < ITEM_COUNT; i++) {
        CHECK(item_made((Item)i) == (i <= ITEM_LAMP));
    }
}

static void test_built_over(void)
{
    stage_open(UNIT_WORKER);
    gear_place(&world, ITEM_LAMP, 1, 7, 3);
    home()->stored = 90;
    home()->goods[MAT_WOOD - 1] = 20;
    act(ACT_BUILD, DIR_EAST, BUILD_FARM);
    CHECK(stage_told(EV_BUILD_STARTED) != NULL && world.find_count == 0 && home()->items[ITEM_LAMP][1] == 1);
}

/* --- knowing ------------------------------------------------------------------------- */

static void test_fog(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    Unit *foe = &world.units[stage_other()];
    int known[ARENA_MAX_FINDS];
    foe->x = 10;
    foe->y = 9;
    gear_place(&world, ITEM_BAG, 0, 10, 9);
    gear_spot(&world, NULL);
    CHECK(arena_known_finds(&world, SIDE_COLONY, known) == 0 && arena_known_finds(&world, SIDE_RIVAL, known) == 1);
    u->x = 9;
    u->y = 8;
    stage_turn();
    CHECK(stage_told(EV_FIND) != NULL && stage_told(EV_FIND)->side == SIDE_COLONY);
    CHECK(arena_known_finds(&world, SIDE_COLONY, known) == 1);
    u->x = 2;
    u->y = 2;
    stage_turn();
    input.takes[stage_other()] = 1; /* the rival takes it, out of sight */
    stage_turn();
    CHECK(foe->item == ITEM_BAG && arena_find_at(&world, 10, 9) < 0);
    CHECK(arena_known_finds(&world, SIDE_COLONY, known) == 1 && arena_known_finds(&world, SIDE_RIVAL, known) == 0);
    u->x = 9;
    u->y = 8;
    stage_turn();
    CHECK(arena_known_finds(&world, SIDE_COLONY, known) == 0 && world.find_count == 0); /* now it knows */
}

static void test_words(void)
{
    stage_open(UNIT_WORKER);
    const int nx = home()->nest_x;
    const int ny = home()->nest_y;
    gear_place(&world, ITEM_LAMP, 3, nx + 4, ny);
    gear_place(&world, ITEM_BAG, 1, nx + 2, ny + 1);
    stage_turn();
    write_bot("void on_item_found(int x, int y, int item) { printf(\"new %d;\", item == LAMP); }\n"
              "void on_colony_turn(void) {\n"
              "    printf(\"%d:\", finds());\n"
              "    for (int i = 0; i < finds(); i++) {\n"
              "        printf(\"%d,%d %d*%d;\", find_x(i) - nest_x(), find_y(i) - nest_y(), find_item(i) == BAG, find_grade(i));\n"
              "    }\n"
              "    printf(\"%d %d %d\", gives(BAG, 3), grade(BAG), items(BAG));\n"
              "}\n"
              "void on_turn_started(void) { if (my_id() == 1) { find_x(finds()); } }\n");
    world.units[0].id = 1;
    think();
    CHECK(strcmp(mind.output, "new 1;new 0;2:2,1 1*1;4,0 0*3;6 -1 0") == 0);
    CHECK(reports[0].failed && strstr(reports[0].error.msg, "find_x(2)") != NULL);
}

/* --- over a whole match ------------------------------------------------------------------ */

static void test_same_again(void)
{
    static Match match;
    static BotProgram theirs;
    static Arena again;
    Worktree wt;
    wt_init(&wt);
    rival_project(1, &wt);
    bot_free(&bot);
    CHECK(bot_build(&bot, &wt) && bot_build(&theirs, &wt));
    wt_free(&wt);
    const MatchStart s = {.setup = {.size = 12, .terrain = TERRAIN_PLAIN, .pace = PACE_NORMAL}, .seed = 4};
    match_restart(&match, &s, 0);
    const Programs programs = {.colony = &bot, .rival = &theirs};
    int took[COLONIES] = {0, 0};
    for (int i = 0; i < 90 && match.arena.outcome == OUTCOME_RUNNING; i++) {
        match_play_turn(&match, &programs);
        for (int e = 0; e < match.log.count; e++) {
            took[match.log.events[e].side % COLONIES] += match.log.events[e].kind == EV_TOOK;
        }
        CHECK(match.arena.find_count <= ARENA_MAX_FINDS);
    }
    CHECK(took[SIDE_COLONY] > 0 && took[SIDE_RIVAL] > 0); /* the rivals go after them too */
    match_state_at(&match, match.arena.turn, &again);
    CHECK(arena_hash(&again) == arena_hash(&match.arena));
    bot_free(&theirs);
}

void test_gear(void)
{
    test_scatter();
    test_take();
    test_table();
    test_note();
    test_fall();
    test_hand();
    test_effects();
    test_built_over();
    test_fog();
    test_words();
    test_same_again();
    bot_free(&bot);
}
