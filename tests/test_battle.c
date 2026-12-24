#include <string.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "test.h"
#include "battle_tests.h"

/* Battles of colonies: maps, works, economy, orders, faults, replay. */

Match battle_match; /* large */
Arena battle_world;
ArenaLog battle_events;
TurnInput battle_input;

bool battle_told(EventKind kind, int value)
{
    for (int i = 0; i < battle_events.count; i++) {
        if (battle_events.events[i].kind == kind && (value < 0 || battle_events.events[i].value == value)) {
            return true;
        }
    }
    return false;
}

void battle_turn(void)
{
    arena_resolve_turn(&battle_world, &battle_input, &battle_events);
    memset(&battle_input, 0, sizeof battle_input);
}

void battle_open_field(bool faults)
{
    arena_generate(&battle_world, &(BattleSetup){.size = 12, .faults = faults}, 5);
    for (int y = 1; y < battle_world.h - 1; y++) {
        for (int x = 1; x < battle_world.w - 1; x++) {
            battle_world.tile[y][x] = battle_world.tile[y][x] == TILE_NEST ? TILE_NEST : TILE_FLOOR;
        }
    }
    memset(&battle_input, 0, sizeof battle_input);
}

/* The player's first rat, away from everyone. */
Unit *battle_loner(Kind kind)
{
    Unit *u = &battle_world.units[0];
    u->kind = kind;
    u->x = 6;
    u->y = 3;
    u->cargo_max = kind_facts(kind)->cargo;
    u->attack = kind_facts(kind)->attack;
    return u;
}

void battle_order(ActionKind kind, int what)
{
    battle_input.intents[0] = (Intent){kind, DIR_EAST, 1, what};
}

static void test_maps(void)
{
    static const int sizes[] = {12, 32, 64};
    static Arena again;
    for (int i = 0; i < 3 * TERRAIN_COUNT * 12; i++) {
        BattleSetup setup = {.size = sizes[i % 3], .terrain = (Terrain)(i / 3 % TERRAIN_COUNT)};
        uint32_t seed = (uint32_t)(i / 9 + 1);
        arena_generate(&battle_world, &setup, seed);
        arena_generate(&again, &setup, seed);
        CHECK(arena_hash(&battle_world) == arena_hash(&again));
        bool mirror = true;
        int walls = 0;
        for (int y = 0; y < battle_world.h; y++) {
            for (int x = 0; x < battle_world.w; x++) {
                int mx = battle_world.w - 1 - x;
                int my = battle_world.h - 1 - y;
                mirror = mirror && battle_world.tile[y][x] == battle_world.tile[my][mx] && battle_world.amount[y][x] == battle_world.amount[my][mx];
                walls += battle_world.tile[y][x] == TILE_WALL;
            }
        }
        CHECK(mirror && battle_world.w == setup.size && (walls > 4 * battle_world.w - 4 || setup.size == 12)); /* not the last resort */
        CHECK(arena_score(&battle_world, SIDE_COLONY) == arena_score(&battle_world, SIDE_RIVAL));
        /* a way from nest to nest, seen by someone who knows the map */
        Colony *c = &battle_world.colony[SIDE_COLONY];
        memcpy(c->seen, battle_world.tile, sizeof c->seen);
        memset(c->visible, 0, sizeof c->visible);
        const Colony *r = &battle_world.colony[SIDE_RIVAL];
        CHECK(arena_route(&battle_world, SIDE_COLONY, c->nest_x, c->nest_y + 1, r->nest_x, r->nest_y) >= 0);
    }
}

bool battle_ready(BotProgram *p, int who)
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

/* The same program on both sides of a mirrored map answers the mirror
 * of the same thing: ties do not favour a corner. */
static void test_fair_ties(void)
{
    battle_open_field(false);
    const int last = battle_world.w - 1;
    for (int c = 0; c < COLONIES; c++) {
        memset(battle_world.colony[c].visible, 0, sizeof battle_world.colony[c].visible);
        for (int y = 0; y <= last; y++) {
            for (int x = 0; x <= last; x++) {
                battle_world.colony[c].seen[y][x] = battle_world.tile[y][x];
            }
        }
    }
    for (int y = 1; y < last; y++) {
        for (int x = 1; x < last; x++) {
            if (battle_world.tile[y][x] != TILE_FLOOR) {
                continue;
            }
            int ours = arena_route(&battle_world, SIDE_COLONY, x, y, 6, 5);
            int theirs = arena_route(&battle_world, SIDE_RIVAL, last - x, last - y, last - 6, last - 5);
            CHECK(ours < 0 ? theirs < 0 : theirs == (ours + 2) % DIR_COUNT);
        }
    }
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
    match_restart(&battle_match, &(MatchStart){.setup = {.size = 12}, .seed = 5}, 1);
    match_play_turn(&battle_match, &(Programs){.colony = &me});
    bot_acted_at(&me, &battle_match.reports[0], where, sizeof where);
    CHECK(battle_match.arena.units[0].side == SIDE_COLONY && strcmp(where, "lib.c:4") == 0);
    bot_free(&me);
    wt_free(&wt);
}

void test_battle(void)
{
    test_rival_search();
    test_rival_supply();
    test_rival_repairs();
    test_rival_trail();
    test_rival_savings();
    test_conquest();
    test_first_sectors();
    test_fair_ties();
    test_allies();
    test_acted_in();
    test_league();
    test_battle_records();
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
