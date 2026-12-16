#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "core/battles.h"
#include "core/files.h"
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
    arena_generate(&world, &(BattleSetup){12, TERRAIN_PLAIN, faults}, 5);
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
        BattleSetup setup = {sizes[i % 3], (Terrain)(i / 3 % TERRAIN_COUNT), false};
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

static void test_works(void)
{
    open_field(false);
    Colony *c = &world.colony[SIDE_COLONY];
    loner(UNIT_ENGINEER);
    order(ACT_BUILD, BUILD_TOWER);
    turn();
    int at = arena_building_at(&world, 7, 3);
    CHECK(at >= 0 && c->stored == 2 && world.buildings[at].work == 6 && told(EV_BUILD_STARTED, 1));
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
    input.orders[SIDE_COLONY] = (ColonyOrder){UNIT_SOLDIER, TECH_CHEEKS + 1, 4};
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

/* who plays home, who plays rival; -1 is the player's starter. */
static Outcome battle(int home, int rival, int size, uint32_t seed, bool faults)
{
    static BotProgram a;
    static BotProgram b;
    CHECK(ready(&a, home) && ready(&b, rival));
    match_restart(&match, &(MatchStart){.setup = {size, TERRAIN_CAVES, faults}, .seed = seed}, 1);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &a, &b);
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
    CHECK(b->foe == FOE_RIVAL && b->foe_index == 0);
    battle_next_foe(b, -1); /* around, past the empty saves and the open one */
    CHECK(b->foe == FOE_SAVE && b->foe_index == 1);
    CHECK(battle_build_foe(b, &foe));
    battle_next_foe(b, 1);
    CHECK(b->foe == FOE_RIVAL && b->foe_index == 0); /* no champion yet */

    arena_generate(&world, &(BattleSetup){12, TERRAIN_PLAIN, false}, 1);
    world.colony[SIDE_COLONY].stored += 30;
    world.colony[SIDE_COLONY].stats.gathered = 10;
    world.colony[SIDE_COLONY].stats.steps = 500;
    CHECK(battle_record_win(b, &world, &wt) && !battle_record_win(b, &world, &wt));
    b->setup = (BattleSetup){64, TERRAIN_RUINS, true};
    battles_save();
    battles_forget();
    b = battles();
    CHECK(b->best[0][0].wins == 2 && b->best[0][0].best_lead == 30 && b->best[0][0].best_cost == 50);
    CHECK(b->setup.size == 64 && b->setup.terrain == TERRAIN_RUINS && b->setup.faults);
    b->foe = FOE_CHAMPION;
    CHECK(battle_build_foe(b, &foe));

    CHECK(rival_notes(2, &wt) && !rival_notes(2, &wt) && wt_read(&wt, "rivais/muralha.txt") != NULL);
    CHECK(bot_build(&foe, &wt)); /* reading material stays out of the build */

    bot_free(&foe);
    wt_free(&wt);
    saves_delete(0);
    saves_delete(1);
    battles_forget();
    CHECK(saves_init(NULL, "x") || !saves_enabled());
}

void test_battle(void)
{
    test_records();
    test_maps();
    test_works();
    test_economy();
    test_faults();
    test_battles();
}
