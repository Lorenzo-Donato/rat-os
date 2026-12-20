#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/rules.h"
#include "arena/rivals.h"
#include "arena/run_code.h"
#include "core/battles.h"
#include "core/handbook.h"
#include "core/conquest.h"
#include "core/difficulty.h"
#include "core/files.h"
#include "core/league.h"
#include "core/saves.h"

/* Battles of colonies: maps, works, economy, orders, faults, replay. */

static Match match; /* large */
static Arena world;
static ArenaLog events;
static TurnInput input;

static bool told(EventKind kind, int value)
{
    for (int i = 0; i < events.count; i++) {
        if (events.events[i].kind == kind && (value < 0 || events.events[i].value == value)) {
            return true;
        }
    }
    return false;
}

static void turn(void)
{
    arena_resolve_turn(&world, &input, &events);
    memset(&input, 0, sizeof input);
}

static void open_field(bool faults)
{
    arena_generate(&world, &(BattleSetup){.size = 12, .faults = faults}, 5);
    for (int y = 1; y < world.h - 1; y++) {
        for (int x = 1; x < world.w - 1; x++) {
            world.tile[y][x] = world.tile[y][x] == TILE_NEST ? TILE_NEST : TILE_FLOOR;
        }
    }
    memset(&input, 0, sizeof input);
}

/* The player's first rat, away from everyone. */
static Unit *loner(Kind kind)
{
    Unit *u = &world.units[0];
    u->kind = kind;
    u->x = 6;
    u->y = 3;
    u->cargo_max = kind_facts(kind)->cargo;
    u->attack = kind_facts(kind)->attack;
    return u;
}

static void order(ActionKind kind, int what)
{
    input.intents[0] = (Intent){kind, DIR_EAST, 1, what};
}

static void test_maps(void)
{
    static const int sizes[] = {12, 32, 64};
    static Arena again;
    for (int i = 0; i < 3 * TERRAIN_COUNT * 12; i++) {
        BattleSetup setup = {.size = sizes[i % 3], .terrain = (Terrain)(i / 3 % TERRAIN_COUNT)};
        uint32_t seed = (uint32_t)(i / 9 + 1);
        arena_generate(&world, &setup, seed);
        arena_generate(&again, &setup, seed);
        CHECK(arena_hash(&world) == arena_hash(&again));
        bool mirror = true;
        int walls = 0;
        for (int y = 0; y < world.h; y++) {
            for (int x = 0; x < world.w; x++) {
                int mx = world.w - 1 - x;
                int my = world.h - 1 - y;
                mirror = mirror && world.tile[y][x] == world.tile[my][mx] && world.amount[y][x] == world.amount[my][mx];
                walls += world.tile[y][x] == TILE_WALL;
            }
        }
        CHECK(mirror && world.w == setup.size && (walls > 4 * world.w - 4 || setup.size == 12)); /* not the last resort */
        CHECK(arena_score(&world, SIDE_COLONY) == arena_score(&world, SIDE_RIVAL));
        /* a way from nest to nest, seen by someone who knows the map */
        Colony *c = &world.colony[SIDE_COLONY];
        memcpy(c->seen, world.tile, sizeof c->seen);
        memset(c->visible, 0, sizeof c->visible);
        const Colony *r = &world.colony[SIDE_RIVAL];
        CHECK(arena_route(&world, SIDE_COLONY, c->nest_x, c->nest_y + 1, r->nest_x, r->nest_y) >= 0);
    }
}

static void test_repair_lesson(void)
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
        open_field(false);
        loner(UNIT_ENGINEER);
        for (int i = 0; i < 3; i++) {
            order(ACT_BUILD, BUILD_TOWER);
            turn();
        }
        int at = arena_building_at(&world, 7, 3);
        CHECK(at >= 0);
        if (at >= 0) {
            Building *tower = &world.buildings[at];
            int full = works_full_hp(&world, tower);
            int stored = world.colony[SIDE_COLONY].stored;
            int wood = world.colony[0].goods[MAT_WOOD - 1];
            int stone = world.colony[0].goods[MAT_STONE - 1];
            tower->hp = full - 1;
            world.colony[0].visible[3][7] = false;
            bot_play_turn(&bot, &world, &events, reports);
            CHECK(tower->hp == full - 1 && !told(EV_REPAIRED, -1));
            bot_play_turn(&bot, &world, &events, reports);
            CHECK(tower->hp == full && told(EV_REPAIRED, 1));
            CHECK(world.colony[SIDE_COLONY].stored == stored);
            bot_play_turn(&bot, &world, &events, reports);
            CHECK(world.colony[0].goods[MAT_WOOD - 1] == wood - 1);
            CHECK(tower->hp == full + (full + 3) / 4 && told(EV_REINFORCED, (full + 3) / 4));
            CHECK(arena_integrity(&world, tower) == 125);
            bot_play_turn(&bot, &world, &events, reports);
            CHECK(!told(EV_REINFORCED, -1) && world.colony[0].goods[MAT_STONE - 1] == stone - 1);
            tower->side = SIDE_RIVAL;
            tower->hp = 1;
            bot_play_turn(&bot, &world, &events, reports);
            CHECK(told(EV_RUINED, -1) && told(EV_LOOT, -1) && world.tile[3][7] == TILE_FLOOR);
            world.colony[0].stored = 50;
            world.colony[0].goods[MAT_STONE - 1] = 10;
            bot_play_turn(&bot, &world, &events, reports);
            CHECK(told(EV_BUILD_STARTED, 1) && tower->level == 1 && tower->work > 0);
            bot_play_turn(&bot, &world, &events, reports);
            bot_play_turn(&bot, &world, &events, reports);
            CHECK(told(EV_BUILT, 1) && tower->work == 0);
        }
        bot_free(&bot);
    }
}

static void test_last_material(void)
{
    open_field(false);
    loner(UNIT_ENGINEER);
    Colony *home = &world.colony[0];
    int other = arena_add_unit(&world, SIDE_COLONY, UNIT_ENGINEER, 7, 4);
    CHECK(other >= 0);
    if (other < 0) return;
    for (int i = 0; i < 2; i++) {
        order(ACT_BUILD, BUILD_TOWER);
        turn();
    }
    /* Two workers finishing one order must not buy a second level. */
    home->stored = 80;
    home->goods[MAT_STONE - 1] = 30;
    order(ACT_BUILD, BUILD_TOWER);
    input.intents[other] = (Intent){ACT_BUILD, DIR_NORTH, 1, BUILD_TOWER};
    turn();
    int at = arena_building_at(&world, 7, 3);
    CHECK(at >= 0);
    if (at < 0) return;
    Building *tower = &world.buildings[at];
    CHECK(tower->level == 1 && !tower->work && home->stored == 80);
    tower->hp = 5;
    home->goods[MAT_WOOD - 1] = 1;
    order(ACT_REPAIR, 0);
    input.intents[other] = (Intent){ACT_REPAIR, DIR_NORTH, 1, 0};
    turn();
    CHECK(tower->hp == 8 && home->goods[MAT_WOOD - 1] == 0);
    CHECK(told(EV_INVALID, REFUSE_WOOD));
    tower->hp = works_full_hp(&world, tower);
    home->goods[MAT_STONE - 1] = 1;
    order(ACT_REINFORCE, 0);
    input.intents[other] = (Intent){ACT_REINFORCE, DIR_NORTH, 1, 0};
    turn();
    CHECK(arena_integrity(&world, tower) == 125 && home->goods[MAT_STONE - 1] == 0);
    CHECK(told(EV_INVALID, REFUSE_REINFORCED));
}

static void test_nest_fall(void)
{
    open_field(false);
    Colony *home = &world.colony[0];
    /* Clear the adjacent tiles and face the nest from opposite directions. */
    for (int i = 2; i < world.unit_count; i++) world.units[i].alive = false;
    Unit *engineer = loner(UNIT_ENGINEER);
    engineer->x = home->nest_x + 1;
    engineer->y = home->nest_y;
    Unit *foe = &world.units[1];
    foe->x = home->nest_x;
    foe->y = home->nest_y + 1;
    foe->attack = 1;
    home->nest_hp = 1;
    home->goods[MAT_WOOD - 1] = 1;
    input.intents[0] = (Intent){ACT_REPAIR, DIR_WEST, 1, 0};
    input.intents[1] = (Intent){ACT_ATTACK, DIR_NORTH, 1, 0};
    turn();
    CHECK(home->nest_hp <= 0 && world.way == WAY_FORCE && world.outcome == OUTCOME_LOST_RIVAL);
    CHECK(told(EV_RUINED, -1) && told(EV_INVALID, REFUSE_INTERRUPTED));
    CHECK(!told(EV_REPAIRED, -1) && home->goods[MAT_WOOD - 1] == 1);
}

static void test_structural_conflicts(void)
{
    open_field(false);
    Unit *engineer = loner(UNIT_ENGINEER);
    Colony *home = &world.colony[0];
    for (int i = 0; i < 3; i++) {
        order(ACT_BUILD, BUILD_TOWER);
        turn();
    }
    int at = arena_building_at(&world, 7, 3);
    CHECK(at >= 0);
    if (at < 0) return;
    Building *b = &world.buildings[at];
    Intent fix = {ACT_REPAIR, DIR_EAST, 1, 0};
    Intent brace = {ACT_REINFORCE, DIR_EAST, 1, 0};
    b->hp = 4;
    CHECK(arena_integrity(&world, b) == 25);
    CHECK(arena_check(&world, 0, &brace) == REFUSE_NEEDS_FULL);
    home->goods[MAT_WOOD - 1] = 0;
    CHECK(arena_check(&world, 0, &fix) == REFUSE_WOOD);
    home->goods[MAT_WOOD - 1] = 1;
    b->hp = works_full_hp(&world, b);
    CHECK(arena_check(&world, 0, &fix) == REFUSE_NOTHING_BROKEN);
    home->goods[MAT_STONE - 1] = 0;
    CHECK(arena_check(&world, 0, &brace) == REFUSE_STONE);
    home->goods[MAT_STONE - 1] = 1;
    engineer->kind = UNIT_WORKER;
    CHECK(arena_check(&world, 0, &brace) == REFUSE_CLASS);
    engineer->kind = UNIT_ENGINEER;
    b->side = SIDE_RIVAL;
    CHECK(arena_check(&world, 0, &brace) == REFUSE_NOT_YOURS);
    CHECK(arena_check(&world, 0, &fix) == REFUSE_NOT_YOURS);
    b->side = SIDE_COLONY;
    Unit *foe = &world.units[1];
    foe->x = 8;
    foe->y = 3;
    foe->hp = foe->max_hp = 30;
    foe->attack = 1;
    b->hp = 4;
    input.intents[0] = fix;
    input.intents[1] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
    turn();
    CHECK(told(EV_INVALID, REFUSE_INTERRUPTED) && !told(EV_REPAIRED, -1));
    CHECK(b->hp < 4 && home->goods[MAT_WOOD - 1] == 1 && told(EV_SHOT, 1));
    foe->attack = 99;
    input.intents[0] = fix;
    input.intents[1] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
    turn();
    CHECK(told(EV_RUINED, -1) && told(EV_INVALID, REFUSE_INTERRUPTED));
    CHECK(!told(EV_REPAIRED, -1) && home->goods[MAT_WOOD - 1] == 1);
    CHECK(arena_integrity(&world, b) == 0 && arena_check(&world, 0, &fix) != REFUSE_NONE);
    CHECK(arena_check(&world, 0, &(Intent){ACT_MOVE, DIR_EAST, 1, 0}) == REFUSE_NONE);
}

static void test_works(void)
{
    open_field(false);
    Colony *c = &world.colony[SIDE_COLONY];
    loner(UNIT_ENGINEER);
    order(ACT_BUILD, BUILD_TOWER);
    turn();
    int at = arena_building_at(&world, 7, 3);
    CHECK(at >= 0 && c->stored == 8 && c->goods[MAT_STONE - 1] == 1 && world.buildings[at].work == 6 && told(EV_BUILD_STARTED, 1));
    order(ACT_BUILD, BUILD_FARM); /* another kind on the same cell */
    turn();
    CHECK(told(EV_INVALID, REFUSE_OCCUPIED));
    for (int i = 0; i < 2; i++) {
        order(ACT_BUILD, BUILD_TOWER);
        turn();
    }
    CHECK(told(EV_BUILT, 1) && arena_count(&world, SIDE_COLONY, BUILD_TOWER) == 1 && world.buildings[at].hp >= 10);
    order(ACT_BUILD, BUILD_TOWER);
    turn();
    CHECK(told(EV_INVALID, REFUSE_POOR)); /* the second level costs twice */

    /* the tower shoots who comes near, and a ruin frees the cell */
    Unit *foe = &world.units[1];
    CHECK(foe->side == SIDE_RIVAL);
    foe->x = 9;
    foe->y = 3;
    turn();
    CHECK(told(EV_SHOT, 3) && foe->hp == foe->max_hp - 3);
    foe->x = 8;
    foe->attack = 99;
    input.intents[1] = (Intent){ACT_ATTACK, DIR_WEST, 1, 0};
    turn();
    CHECK(told(EV_RUINED, -1) && arena_building_at(&world, 7, 3) < 0 && world.tile[3][7] == TILE_FLOOR);

    loner(UNIT_SOLDIER);
    c->stored = 50;
    order(ACT_BUILD, BUILD_FENCE);
    turn();
    CHECK(told(EV_INVALID, REFUSE_CLASS));
}

static void test_economy(void)
{
    open_field(false);
    Colony *c = &world.colony[SIDE_COLONY];
    loner(UNIT_ENGINEER);
    c->stored = 100;
    input.orders[SIDE_COLONY] = (ColonyOrder){.recruit = UNIT_SOLDIER, .research = TECH_CHEEKS + 1, .line = 4};
    turn();
    CHECK(told(EV_ORDER_REFUSED, REFUSE_NEEDS_BARRACKS) && told(EV_ORDER_REFUSED, REFUSE_NEEDS_LAB));
    for (int i = 0; i < 3; i++) {
        order(ACT_BUILD, BUILD_FARM);
        input.orders[SIDE_COLONY].recruit = UNIT_WORKER;
        turn();
    }
    CHECK(arena_population(&world, SIDE_COLONY) == 6 && arena_population_max(&world, SIDE_COLONY) == 9);
    int before = c->stored;
    for (int i = 0; i < 12; i++) {
        turn();
    }
    CHECK(c->stored == before + 2 && c->stats.produced >= 2); /* one byte every 6 turns */
    c->stored = 0;
    while (world.turn % UPKEEP_EVERY != UPKEEP_EVERY - 1) {
        c->stored = 0;
        turn();
    }
    c->stored = 0;
    int hp = world.units[2].hp;
    turn();
    CHECK(told(EV_HUNGRY, -1) && world.units[2].hp == hp - 1);

    /* cargo from one rat to another, as far as it fits */
    Unit *u = loner(UNIT_WORKER);
    Unit *carrier = &world.units[2];
    CHECK(carrier->side == SIDE_COLONY);
    carrier->x = 7;
    carrier->y = 2;
    carrier->cargo_max = 10;
    carrier->cargo = 8;
    u->y = 2;
    u->cargo = 3;
    order(ACT_DROP, 0);
    turn();
    CHECK(told(EV_GAVE, 2) && u->cargo == 1 && carrier->cargo == 10);
}

static void test_faults(void)
{
    open_field(true);
    Colony *c = &world.colony[SIDE_COLONY];
    Unit *u = loner(UNIT_ENGINEER);
    input.faults[0] = FAULT_CORRUPT + 1;
    input.leaks[0] = 5;
    turn();
    int x = -1;
    int y = -1;
    for (int d = 0; d < DIR_COUNT; d++) {
        if (world.tile[u->y + dir_dy(d)][u->x + dir_dx(d)] == TILE_CORRUPT) {
            x = u->x + dir_dx(d);
            y = u->y + dir_dy(d);
            input.intents[0] = (Intent){ACT_REPAIR, d, 1, 0};
        }
    }
    CHECK(x >= 0 && c->debt == 5 && bot_budget(&world, SIDE_COLONY) == BOT_STEP_BUDGET * 95 / 100);
    Intent clean = input.intents[0];
    turn();
    input.intents[0] = clean;
    turn();
    CHECK(told(EV_CLEANED, -1) && world.tile[y][x] == TILE_FLOOR);
    input.faults[0] = FAULT_STUN + 1;
    turn();
    order(ACT_MOVE, 0);
    turn();
    CHECK(told(EV_INVALID, REFUSE_STUNNED));
    order(ACT_MOVE, 0);
    turn();
    CHECK(told(EV_MOVED, -1));

    /* without them, the same mistakes cost nothing */
    open_field(false);
    input.faults[0] = FAULT_CORRUPT + 1;
    input.leaks[0] = 9;
    turn();
    CHECK(world.colony[SIDE_COLONY].debt == 0 && !told(EV_FAULT, -1));
}

static bool ready(BotProgram *p, int who)
{
    Worktree wt;
    wt_init(&wt);
    if (who < 0) {
        battle_starter_project(&wt);
    } else {
        rival_project(who, &wt);
    }
    bot_init(p);
    bool ok = bot_build(p, &wt);
    wt_free(&wt);
    return ok;
}

/* Exercise the actual rival search under interference. Same distance:
 * left column first, upper cell before lower, then the right tip. */
static void test_rival_search(void)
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
    open_field(false);
    Unit *u = loner(UNIT_ENGINEER);
    world.now = ROUND_JAMMING;
    Colony *c = &world.colony[SIDE_COLONY];
    memset(c->seen, TILE_FLOOR, sizeof c->seen);
    static const int cells[] = {403, 601, 605, 803};
    /* North and south at distance two from (6,3). */
    for (int i = 0; i < 4; i++) c->seen[cells[i] % 100][cells[i] / 100] = TILE_CRUMBS;
    for (int i = 0; i <= 4; i++) {
        BotReport mind;
        bot_plan(&bot, &world, SIDE_COLONY, EVERY_PILOT, NULL, &input, reports, &mind);
        CHECK(!reports[0].failed && u->memory[0] == (i < 4 ? cells[i] : -1));
        if (i < 4) c->seen[cells[i] % 100][cells[i] / 100] = TILE_FLOOR;
    }
    memset(&input, 0, sizeof input);
    bot_free(&bot);
}

static void test_rival_supply(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    BotReport mind;
    CHECK(ready(&bot, 7));
    arena_generate(&world, &(BattleSetup){.size = 64}, 5);
    Colony *c = &world.colony[SIDE_COLONY];
    c->stored = 3;
    c->shared[6] = MAT_WOOD;
    memset(&input, 0, sizeof input);
    bot_plan(&bot, &world, SIDE_COLONY, EVERY_PILOT, NULL, &input, reports, &mind);
    CHECK(!mind.failed && !c->shared[6] && !input.orders[0].recruit && !input.orders[0].research);

    /* After farm and tower, only an early surplus changes the plan. */
    c->shared[3] = 2;
    world.now = ROUND_CALM;
    for (int i = 0; i < 3; i++) {
        world.turn = i == 2 ? 60 : 59;
        c->stored = i == 0 ? 8 : 9;
        memset(&input, 0, sizeof input);
        bot_plan(&bot, &world, SIDE_COLONY, EVERY_PILOT, NULL, &input, reports, &mind);
        CHECK(!mind.failed && c->shared[7] == (i == 1));
    }
    bot_free(&bot);
    memset(&input, 0, sizeof input);
}

static void test_rival_repairs(void)
{
    static BotProgram bot;
    static BotReport reports[ARENA_MAX_UNITS];
    open_field(false);
    loner(UNIT_ENGINEER);
    CHECK(ready(&bot, 7));
    bot_play_turn(&bot, &world, &events, reports);
    /* No trap or work nearby. The old full patrol used 282 steps.
     * Keep this below the next 50-step initiative band. */
    CHECK(!reports[0].failed && reports[0].steps > 0 && reports[0].steps < 250);
    bot_free(&bot);

    open_field(false);
    loner(UNIT_ENGINEER);
    for (int i = 0; i < 3; i++) {
        order(ACT_BUILD, BUILD_TOWER);
        turn();
    }
    int at = arena_building_at(&world, 7, 3);
    CHECK(at >= 0);
    if (at < 0) return;
    CHECK(ready(&bot, 7));
    world.buildings[at].hp = 2;
    /* A remembered resource during jamming must neither block a repair
     * nor be replaced by its cooldown. */
    world.units[0].memory[5] = 8;
    world.units[0].memory[6] = 10;
    world.colony[0].goods[MAT_WOOD - 1] = 5;
    bot_play_turn(&bot, &world, &events, reports);
    CHECK(world.buildings[at].hp > 2 && told(EV_REPAIRED, -1));
    CHECK(world.colony[0].goods[MAT_WOOD - 1] == 4);
    CHECK(world.units[0].memory[5] == 8 && world.units[0].memory[6] == 10);
    CHECK(world.units[0].memory[4] == world.turn + 2);
    bot_free(&bot);
}

/* who plays home, who plays rival; -1 is the player's starter. */
static Outcome battle(int home, int rival, int size, uint32_t seed, bool faults)
{
    static BotProgram a;
    static BotProgram b;
    CHECK(ready(&a, home) && ready(&b, rival));
    match_restart(&match, &(MatchStart){.setup = {.size = size, .terrain = TERRAIN_CAVES, .faults = faults}, .seed = seed}, 1);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &(Programs){.colony = &a, .rival = &b});
    }
    bot_free(&a);
    bot_free(&b);
    return match.arena.outcome;
}

static void test_battles(void)
{
    for (int r = 0; r < rival_count(); r++) {
        Outcome o = battle(r, (r + 1) % rival_count(), 12, 3, true);
        CHECK(o != OUTCOME_RUNNING && match.arena.colony[SIDE_COLONY].stats.gathered > 0);
        /* the replay of what decided every turn ends in the same world */
        match_state_at(&match, match.arena.turn, &world);
        CHECK(arena_hash(&world) == arena_hash(&match.arena) && world.outcome == match.arena.outcome);
        if (r == 0) {
            CHECK(match.arena.colony[SIDE_COLONY].stats.faults > 0 && match.arena.colony[SIDE_COLONY].debt > 0);
        }
    }
    battle(3, 1, 32, 2, false);
    CHECK(match.arena.colony[SIDE_COLONY].stats.produced > 0 && match.arena.building_count > 2);
    CHECK(battle(-1, 1, 32, 2, false) == OUTCOME_LOST_RIVAL); /* the starter is not enough */
}

/* What a save keeps: the setup, the records, the champion; and foes
 * taken from another save. */
static void test_records(void)
{
    static BotProgram foe;
    Worktree wt;
    char path[SAVE_PATH_BYTES];
    CHECK(file_make_dir("battle_test_data") && saves_init("battle_test_data", "x"));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i);
    }
    CHECK(saves_create(1, "Bia", 1) && save_file_path("arena-colonia.wt", path, sizeof path));
    wt_init(&wt);
    battle_starter_project(&wt);
    CHECK(wt_save(&wt, path));
    CHECK(saves_create(0, "Ana", 2));
    battles_forget();

    Battles *b = battles();
    CHECK(b->foe.by == BY_RIVAL && b->foe.index == 0);
    b->foe = commander_next(b->foe, -1, false); /* around, past the empty saves and the open one */
    CHECK(b->foe.by == BY_SAVE && b->foe.index == 1);
    CHECK(commander_build(b->foe, &foe));
    b->foe = commander_next(b->foe, 1, false);
    CHECK(b->foe.by == BY_RIVAL && b->foe.index == 0); /* no champion yet */

    arena_generate(&world, &(BattleSetup){.size = 12}, 1);
    world.colony[SIDE_COLONY].stored += 30 * IDLE_BYTES; /* in the nest, they count for less */
    CHECK(arena_score(&world, SIDE_COLONY) - arena_score(&world, SIDE_RIVAL) == 30);
    world.colony[SIDE_COLONY].stats.gathered = 10;
    world.colony[SIDE_COLONY].stats.steps = 500;
    CHECK(battle_record_win(b, &world) && !battle_record_win(b, &world));
    b->setup = (BattleSetup){.size = 64, .terrain = TERRAIN_RUINS, .faults = true};
    CHECK(!b->sealed && b->solo == 0);
    b->free = b->sealed = true;
    world.outcome = OUTCOME_WON;
    battle_record_solo(b, &world);
    world.outcome = OUTCOME_LOST_RIVAL;
    battle_record_solo(b, &world);
    battles_forget();
    b = battles();
    CHECK(b->sealed && b->solo == 2 && b->solo_wins == 1 && battle_next().sealed);
    b->free = false; /* a run is never sealed: it is written as it goes */
    CHECK(!battle_next().sealed);
    b->ally = (Commander){BY_RIVAL, 1}; /* the game's colonies can join a run, a finished program cannot */
    CHECK(battle_next().ally.by == BY_RIVAL && battle_next().ally.index == 1);
    b->ally = (Commander){BY_CHAMPION, 0};
    CHECK(battle_next().ally.by == BY_NOBODY);
    b->ally = (Commander){BY_RIVAL, 1};
    b->conquest = true;
    CHECK(battle_next().ally.by == BY_NOBODY);
    b->conquest = false;
    const int wins = b->run_wins;
    world.outcome = OUTCOME_WON;
    battle_record_run(b, &world, true);
    CHECK(b->run_wins == wins);
    battle_record_run(b, &world, false);
    CHECK(b->run_wins == wins + 1);
    CHECK(b->best[0][0].wins == 2 && b->best[0][0].best_lead == 30 && b->best[0][0].best_cost == 50);
    CHECK(b->setup.size == 64 && b->setup.terrain == TERRAIN_RUINS && b->setup.faults);
    battle_crown(&wt);
    b->foe = (Commander){BY_CHAMPION, 0};
    CHECK(commander_build(b->foe, &foe));

    CHECK(rival_notes(2, &wt) && !rival_notes(2, &wt) && wt_read(&wt, "rivais/muralha.txt") != NULL);
    CHECK(bot_build(&foe, &wt)); /* reading material stays out of the build */

    bot_free(&foe);
    wt_free(&wt);
    saves_delete(0);
    saves_delete(1);
    battles_forget();
    CHECK(saves_init(NULL, "x") || !saves_enabled());
}

/* A colony keeps what it won, also on disk; the rival starts ahead. */
static void test_conquest(void)
{
    CHECK(file_make_dir("battle_test_data") && saves_init("battle_test_data", "x") && saves_create(0, "Ana", 2));
    battles_forget();
    conquest_forget();
    for (int i = 0; i < sector_count(); i++) {
        const Sector *s = sector_at(i);
        arena_generate(&world, &s->setup, s->seed);
        CHECK(s->rival < rival_count() && world.w == s->setup.size);
        CHECK(world.colony[SIDE_RIVAL].stored == 12 + s->setup.start[SIDE_RIVAL].bytes && world.colony[SIDE_COLONY].stored == 12);
    }
    battles()->conquest = true;
    Battles next = battle_next();
    CHECK(next.setup.size == 12 && next.foe.by == BY_RIVAL && next.foe.index == 0 && next.setup.start[SIDE_COLONY].bytes == 0);

    arena_generate(&world, &next.setup, next.seed);
    world.outcome = OUTCOME_LOST_RIVAL;
    conquest_record(conquest(), &world);
    CHECK(conquest()->held == 0 && conquest()->battles == 1 && conquest()->siege == 1);
    /* insisting wears the sector down, but not for a purist */
    Conquest c = {.held = 3};
    const HeadStart whole = sector_at(3)->setup.start[SIDE_RIVAL];
    CHECK(conquest_garrison(&c).bytes == whole.bytes && conquest_garrison(&c).techs == whole.techs);
    c.siege = 2;
    CHECK(conquest_garrison(&c).bytes == whole.bytes / 2 && conquest_battle(&c, battles()).setup.start[SIDE_RIVAL].bytes == whole.bytes / 2);
    c.siege = 9;
    CHECK(conquest_garrison(&c).bytes == 0 && conquest_garrison(&c).techs == 0);
    const Level level = level_now();
    level_set(LEVEL_PURIST);
    CHECK(conquest_garrison(&c).bytes == whole.bytes);
    level_set(level);
    world.outcome = OUTCOME_WON;
    world.colony[SIDE_COLONY].stored = 41;
    world.colony[SIDE_COLONY].tech[TECH_TEETH] = true;
    conquest_record(conquest(), &world);
    battles_save();
    battles_forget();
    conquest_forget();
    CHECK(battles()->conquest && conquest()->held == 1 && conquest()->bytes == 10 && conquest()->wins == 1 && conquest()->siege == 0);
    next = battle_next();
    arena_generate(&world, &next.setup, next.seed);
    CHECK(world.colony[SIDE_COLONY].stored == 22 && world.colony[SIDE_COLONY].tech[TECH_TEETH] && !world.colony[SIDE_RIVAL].tech[TECH_TEETH]);
    for (int i = 0; i < 2 * sector_count(); i++) {
        world.outcome = OUTCOME_WON;
        conquest_record(conquest(), &world);
    }
    CHECK(conquest()->held == sector_count() && conquest_sector(conquest()) == sector_count() - 1);
    saves_delete(0);
    battles_forget();
    conquest_forget();
    CHECK(saves_init(NULL, "x") || !saves_enabled());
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
    match_restart(&match, &start, 1);
    Arena *a = &match.arena;
    CHECK(a->run && a->max_turns == RUN_ROUNDS * a->round_every);
    while (a->outcome == OUTCOME_RUNNING) {
        if (player >= 0) {
            match_pick(&match, run_rival_card(player, a, SIDE_COLONY));
            run_rival_adapt(&me, player, a, SIDE_COLONY, true);
        } else if (!me.ok) {
            Worktree wt;
            wt_init(&wt);
            run_starter_project(&wt);
            me.locked = bot_locks(a, SIDE_COLONY);
            CHECK(bot_build(&me, &wt));
            wt_free(&wt);
        }
        match_play_turn(&match, &(Programs){.colony = &me, .rival = &foe});
    }
    bot_free(&me);
    bot_free(&foe);
    return a->outcome;
}

/* The first sectors can be won, but not with the project as it comes. */
static void test_first_sectors(void)
{
    for (int sector = 0; sector < 3; sector++) {
        int stayed = 0;
        int adapted = 0;
        for (uint32_t luck = 0; luck < 4; luck++) {
            stayed += fight(-1, sector, luck) == OUTCOME_WON;
            adapted += fight(1, sector, luck) == OUTCOME_WON;
        }
        CHECK(stayed == 0);
        CHECK(adapted >= 2);
    }
}

/* The same program on both sides of a mirrored map answers the mirror
 * of the same thing: ties do not favour a corner. */
static void test_fair_ties(void)
{
    open_field(false);
    const int last = world.w - 1;
    for (int c = 0; c < COLONIES; c++) {
        memset(world.colony[c].visible, 0, sizeof world.colony[c].visible);
        for (int y = 0; y <= last; y++) {
            for (int x = 0; x <= last; x++) {
                world.colony[c].seen[y][x] = world.tile[y][x];
            }
        }
    }
    for (int y = 1; y < last; y++) {
        for (int x = 1; x < last; x++) {
            if (world.tile[y][x] != TILE_FLOOR) {
                continue;
            }
            int ours = arena_route(&world, SIDE_COLONY, x, y, 6, 5);
            int theirs = arena_route(&world, SIDE_RIVAL, last - x, last - y, last - 6, last - 5);
            CHECK(ours < 0 ? theirs < 0 : theirs == (ours + 2) % DIR_COUNT);
        }
    }
}

/* Two programs in one colony: each runs its own rats, and only them. */
static void test_allies(void)
{
    static BotProgram me;
    static BotProgram ally;
    static BotProgram foe;
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", "void on_turn_started(void) { if (look(my_x() + 1, my_y()) == FLOOR) { move(EAST); } }\n"
                           "void on_colony_turn(void) { share(0, shared(0) + 1); }");
    CHECK(bot_build(&me, &wt));
    wt_write(&wt, "bot.c", "void on_turn_started(void) { }\nvoid on_colony_turn(void) { share(1, shared(1) + 1); }");
    CHECK(bot_build(&ally, &wt) && bot_build(&foe, &wt));
    MatchStart start = {.setup = {.size = 12}, .seed = 5};
    const Programs p = {&me, &ally, &foe};
    match_restart(&match, &start, 1);
    for (int i = 0; i < 10; i++) {
        match_play_turn(&match, &p);
    }
    int mine = 0;
    int theirs = 0;
    for (int i = 0; i < match.arena.unit_count; i++) {
        if (match.arena.units[i].side == SIDE_COLONY) {
            CHECK(match.reports[i].ally == (match.arena.units[i].pilot == 1) && match.reports[i].ran);
            mine += match.arena.units[i].pilot == 0;
            theirs += match.arena.units[i].pilot == 1;
        }
    }
    CHECK(mine == 2 && theirs == 1);
    CHECK(match.arena.colony[SIDE_COLONY].shared[0] == 5 && match.arena.colony[SIDE_COLONY].shared[1] == 5);
    match_state_at(&match, 10, &world);
    CHECK(arena_hash(&world) == arena_hash(&match.arena)); /* the replay needs no programs */
    bot_free(&me);
    bot_free(&ally);
    bot_free(&foe);
    wt_free(&wt);
}

/* An action says which file asked for it, and not only the line. */
static void test_acted_in(void)
{
    static BotProgram me;
    Worktree wt;
    char where[80];
    wt_init(&wt);
    wt_write(&wt, "bot.c", "void go(void);\nvoid on_turn_started(void) { go(); }");
    wt_write(&wt, "lib.c", "\n\n\nvoid go(void) { move(EAST); }");
    CHECK(bot_build(&me, &wt));
    match_restart(&match, &(MatchStart){.setup = {.size = 12}, .seed = 5}, 1);
    match_play_turn(&match, &(Programs){.colony = &me});
    bot_acted_at(&me, &match.reports[0], where, sizeof where);
    CHECK(match.arena.units[0].side == SIDE_COLONY && strcmp(where, "lib.c:4") == 0);
    bot_free(&me);
    wt_free(&wt);
}

static void test_league(void)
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

void test_battle(void)
{
    test_rival_search();
    test_rival_supply();
    test_rival_repairs();
    test_conquest();
    test_first_sectors();
    test_fair_ties();
    test_allies();
    test_acted_in();
    test_league();
    test_records();
    test_maps();
    test_works();
    test_repair_lesson();
    test_structural_conflicts();
    test_last_material();
    test_nest_fall();
    test_economy();
    test_faults();
    test_battles();
}
