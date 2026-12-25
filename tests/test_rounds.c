#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "arena/round_words.h"
#include "arena/rules.h"
#include "battle/battles.h"
#include "battle/difficulty.h"
#include "core/files.h"
#include "core/saves.h"
#include "guide/handbook.h"
#include "progress/save_files.h"

/* Rounds, spells, the works that came with them, and the
 * levels of difficulty. */

static Arena world;
static ArenaLog events;
static TurnInput input;
static Match match; /* large */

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
    for (int i = 0; i < events.count; i++) {
        const ArenaEvent *ev = &events.events[i];
        if ((ev->kind == EV_INVALID || ev->kind == EV_ORDER_REFUSED) && ev->value == (int)why) {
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

/* Nothing but floor and the nests. The rival's rats stay at home. */
static void open_field(void)
{
    arena_generate(&world, &(BattleSetup){.size = 12}, 5);
    for (int y = 1; y < world.h - 1; y++) {
        for (int x = 1; x < world.w - 1; x++) {
            world.tile[y][x] = world.tile[y][x] == TILE_NEST ? TILE_NEST : TILE_FLOOR;
            world.amount[y][x] = 0;
        }
    }
    world.bug_max = 0;
    for (int i = 0; i < world.unit_count; i++) {
        world.units[i].alive = world.units[i].side != SIDE_BUGS;
    }
    memset(&input, 0, sizeof input);
}

/* The player's i-th rat, added if there are not so many. */
static Unit *rat_at(int i, int x, int y)
{
    int seen = 0;
    for (int u = 0; u < world.unit_count; u++) {
        if (world.units[u].side == SIDE_COLONY && world.units[u].alive && seen++ == i) {
            world.units[u].x = x;
            world.units[u].y = y;
            return &world.units[u];
        }
    }
    int slot = arena_add_unit(&world, SIDE_COLONY, UNIT_WORKER, x, y);
    CHECK(slot >= 0);
    return &world.units[slot >= 0 ? slot : 0];
}

static void act(const Unit *u, ActionKind kind, int dir, int what)
{
    input.intents[u - world.units] = (Intent){.kind = kind, .dir = dir, .line = 1, .what = what};
}

static Building *put(Kind kind, int x, int y)
{
    Building *b = &world.buildings[world.building_count++];
    *b = (Building){.kind = kind, .side = SIDE_COLONY, .x = x, .y = y, .level = 1, .hp = 5};
    world.tile[y][x] = TILE_BUILDING;
    return b;
}

/* --- rounds ------------------------------------------------------------------------ */

static bool mirrored(const Arena *a)
{
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            int mx = a->w - 1 - x;
            int my = a->h - 1 - y;
            if (a->tile[y][x] != a->tile[my][mx] || a->amount[y][x] != a->amount[my][mx]) {
                return false;
            }
        }
    }
    return true;
}

/* Floor nobody can walk to. A new map may have a pocket or two. */
static int sealed_off(const Arena *a)
{
    int n = 0;
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    arena_flood(a, reached);
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            n += a->tile[y][x] == TILE_FLOOR && !reached[y][x];
        }
    }
    return n;
}

/* Left to itself, the map keeps changing and stays fair and walkable. */
static void test_map_changes(void)
{
    static const int sizes[3] = {12, 32, 64};
    unsigned kinds = 0;
    for (int i = 0; i < 24; i++) {
        arena_generate(&world, &(BattleSetup){.size = sizes[i % 3], .terrain = (Terrain)(i % TERRAIN_COUNT), .pace = PACE_WILD}, 100u + (uint32_t)i);
        CHECK(world.round_every > 0 && world.now == ROUND_CALM && arena_round_left(&world) == world.round_every);
        static Arena before;
        before = world;
        for (int t = 0; t < 150; t++) {
            RoundKind next = world.next;
            for (int u = 0; u < world.unit_count; u++) {
                world.units[u].alive = world.units[u].alive && world.units[u].side != SIDE_BUGS;
            }
            turn();
            if (told(EV_ROUND) != NULL) {
                CHECK(world.now == next && world.next != world.now && (arena_log_triggers(&world, &events) & STOP_ROUND) != 0);
                kinds |= 1u << world.now;
            }
        }
        CHECK(mirrored(&world) && sealed_off(&world) <= sealed_off(&before));
        CHECK(memcmp(before.tile, world.tile, sizeof before.tile) != 0);
    }
    CHECK(kinds == (1u << ROUND_KINDS) - 2u); /* all of them came, but the calm one it starts with */

    arena_generate(&world, &(BattleSetup){.size = 12}, 7); /* without rounds nothing moves */
    CHECK(arena_round_left(&world) == 0 && arena_forecast(&world, SIDE_COLONY) == -1);
}

static void test_round_rules(void)
{
    open_field();
    Building *damaged_farm = put(BUILD_FARM, 6, 6);
    damaged_farm->hp = kind_facts(BUILD_FARM)->hp;
    int capacity = arena_population_max(&world, SIDE_COLONY);
    damaged_farm->hp /= 2;
    CHECK(arena_population_max(&world, SIDE_COLONY) < capacity);
    int harvested = world.colony[0].stats.produced;
    for (int i = 0; i < 12; i++) turn();
    CHECK(world.colony[0].stats.produced == harvested + 1);
    open_field();
    put(BUILD_FARM, 6, 6)->hp = kind_facts(BUILD_FARM)->hp;
    world.now = ROUND_DROUGHT;
    int before = world.colony[SIDE_COLONY].stored;
    for (int i = 0; i < 12; i++) {
        turn();
    }
    CHECK(world.colony[SIDE_COLONY].stored == before);
    world.now = ROUND_CALM;
    for (int i = 0; i < 12; i++) {
        turn();
    }
    CHECK(world.colony[SIDE_COLONY].stored > before);

    for (int i = 0; i < 9; i++) {
        rat_at(i, 2 + i, 8);
    }
    int due = arena_upkeep(&world, SIDE_COLONY);
    world.now = ROUND_COLD;
    CHECK(due > 0 && arena_upkeep(&world, SIDE_COLONY) == 2 * due);
    put(BUILD_INN, 8, 6);
    CHECK(arena_upkeep(&world, SIDE_COLONY) < 2 * due);

    int farm = arena_price(&world, SIDE_COLONY, BUILD_FARM);
    int lab = arena_price(&world, SIDE_COLONY, BUILD_LAB);
    world.now = ROUND_SALE;
    world.on_sale = BUILD_FARM;
    CHECK(arena_price(&world, SIDE_COLONY, BUILD_FARM) == (farm + 1) / 2 && arena_price(&world, SIDE_COLONY, BUILD_LAB) == lab);

    world.now = ROUND_CALM;
    int steps = bot_budget(&world, SIDE_COLONY);
    world.now = ROUND_BLACKOUT;
    CHECK(bot_budget(&world, SIDE_COLONY) == steps / BLACKOUT_SHARE);
}

/* --- works ---------------------------------------------------------------------------- */

static void test_dig(void)
{
    open_field();
    Unit *u = rat_at(0, 6, 1);
    act(u, ACT_DIG, DIR_NORTH, 0);
    turn();
    CHECK(refused(REFUSE_NO_WALL)); /* the edge of the map holds */
    act(u, ACT_DIG, DIR_SOUTH, 0);
    turn();
    CHECK(refused(REFUSE_NO_WALL)); /* floor */
    world.tile[2][6] = TILE_WALL;
    int turns = 0;
    while (world.tile[2][6] == TILE_WALL && turns < 40) {
        act(u, ACT_DIG, DIR_SOUTH, 0);
        turn();
        turns++;
    }
    CHECK(turns > 1 && turns < 40 && told(EV_DUG) != NULL && world.amount[2][6] == 0);
}

static void test_pipe_and_inn(void)
{
    open_field();
    const Colony *c = &world.colony[SIDE_COLONY];
    int way = c->nest_x < world.w / 2 ? 1 : -1;
    Building *cut = put(BUILD_PIPE, c->nest_x + way, c->nest_y);
    put(BUILD_PIPE, c->nest_x + 2 * way, c->nest_y);
    int far = c->nest_x + 3 * way;
    put(BUILD_PIPE, far, c->nest_y);
    CHECK(arena_piped(&world, SIDE_COLONY, far, c->nest_y) && !arena_piped(&world, SIDE_RIVAL, far, c->nest_y));

    Unit *u = rat_at(0, far + way, c->nest_y);
    int dir = way > 0 ? DIR_WEST : DIR_EAST;
    u->cargo = 3;
    int before = c->stored;
    act(u, ACT_DROP, dir, 0);
    turn();
    CHECK(told(EV_DELIVERED) != NULL && u->cargo == 0 && c->stored == before + 2); /* the pipe keeps one */

    cut->work = 1; /* one piece missing and the rest leads nowhere */
    CHECK(!arena_piped(&world, SIDE_COLONY, far, c->nest_y));
    u->cargo = 3;
    act(u, ACT_DROP, dir, 0);
    turn();
    CHECK(refused(REFUSE_NOT_NEST) && u->cargo == 3);

    int most = arena_population_max(&world, SIDE_COLONY);
    put(BUILD_INN, 6, 6);
    CHECK(arena_population_max(&world, SIDE_COLONY) > most);
    u = rat_at(0, 7, 6);
    u->hp = 1;
    for (int i = 0; i < 6; i++) {
        turn();
    }
    CHECK(u->hp == 3);
}

/* --- spells ----------------------------------------------------------------------------- */

static void cast(Spell s)
{
    input.orders[SIDE_COLONY].cast = (int)s;
    turn();
}

static void test_patterns(void)
{
    static const int at[SPELL_COUNT][4][2] = {
        [SPELL_FLOW] = {{5, 5}, {6, 5}, {7, 5}, {2, 9}}, [SPELL_RUSH] = {{5, 7}, {6, 6}, {7, 5}, {2, 9}},
        [SPELL_SHIELD] = {{5, 5}, {5, 6}, {4, 5}, {2, 9}}, [SPELL_SWEEP] = {{5, 5}, {6, 5}, {5, 6}, {6, 6}},
        [SPELL_FORK] = {{5, 5}, {6, 5}, {7, 5}, {6, 6}},
    };
    for (int s = 1; s < SPELL_COUNT; s++) {
        open_field();
        world.colony[SIDE_COLONY].charge = CHARGE_MAX;
        for (int i = 0; i < 4; i++) {
            rat_at(i, 2 + 2 * i, i % 2 == 0 ? 8 : 10);
        }
        cast((Spell)s);
        CHECK(refused(REFUSE_NO_PATTERN) && world.colony[SIDE_COLONY].charge == CHARGE_MAX);
        for (int i = 0; i < 4; i++) {
            rat_at(i, at[s][i][0], at[s][i][1]);
        }
        CHECK(arena_formed(&world, SIDE_COLONY, (Spell)s));
        int price = spell_price(&world, SIDE_COLONY, (Spell)s);
        int rats = arena_population(&world, SIDE_COLONY);
        cast((Spell)s);
        const Colony *c = &world.colony[SIDE_COLONY];
        CHECK(told(EV_CAST) != NULL && c->charge == CHARGE_MAX - price + 1); /* the first time gives one back */
        CHECK(spell_price(&world, SIDE_COLONY, (Spell)s) > price);
        CHECK(spell_on(&world, SIDE_COLONY, (Spell)s) == (spell_length((Spell)s) > 0));
        CHECK(arena_population(&world, SIDE_COLONY) == rats + (s == SPELL_FORK));
        world.colony[SIDE_COLONY].charge = 0;
        cast((Spell)s);
        CHECK(refused(REFUSE_NO_CHARGE) || refused(REFUSE_NO_PATTERN));
    }
}

/* Each one gives something and takes something. */
static void test_spell_bargains(void)
{
    open_field();
    Colony *c = &world.colony[SIDE_COLONY];
    Unit *u = rat_at(0, 6, 5);
    world.tile[5][7] = TILE_CRUMBS;
    world.amount[5][7] = 9;
    c->spell = SPELL_FLOW;
    c->spell_left = 2;
    act(u, ACT_GATHER, DIR_EAST, 0);
    turn();
    CHECK(u->cargo == 2 && world.amount[5][7] == 7);
    CHECK(spell_damage(&world, SIDE_COLONY, 2) == 3);
    u->cargo = 0;
    c->spell = SPELL_RUSH;
    c->spell_left = 1;
    CHECK(spell_attack(&world, u) > u->attack);
    act(u, ACT_GATHER, DIR_EAST, 0);
    turn();
    CHECK(refused(REFUSE_SPELL) && u->cargo == 0 && c->spell == SPELL_NONE); /* and it ran out */

    int slot = arena_add_unit(&world, SIDE_RIVAL, UNIT_WORKER, 6, 6);
    c->spell = SPELL_SHIELD;
    c->spell_left = 5;
    CHECK(spell_damage(&world, SIDE_COLONY, 2) == 0 && spell_damage(&world, SIDE_RIVAL, 2) == 2);
    act(u, ACT_ATTACK, DIR_SOUTH, 0);
    turn();
    CHECK(refused(REFUSE_SPELL) && slot >= 0 && world.units[slot].hp == world.units[slot].max_hp);

    open_field(); /* sweeping mends everything and stops everybody */
    c->charge = CHARGE_MAX;
    c->debt = 30;
    Unit *square[4];
    for (int i = 0; i < 4; i++) {
        square[i] = rat_at(i, 5 + i % 2, 5 + i / 2);
    }
    square[0]->hp = 1;
    cast(SPELL_SWEEP);
    CHECK(c->debt == 0 && square[0]->hp == square[0]->max_hp);
    act(square[0], ACT_MOVE, DIR_NORTH, 0);
    turn();
    CHECK(refused(REFUSE_STUNNED));
    act(square[0], ACT_MOVE, DIR_NORTH, 0);
    turn();
    CHECK(refused(REFUSE_STUNNED));
    act(square[0], ACT_MOVE, DIR_NORTH, 0);
    turn();
    CHECK(!refused(REFUSE_STUNNED) && square[0]->y == 4);
}

/* --- thinking little ---------------------------------------------------------------------- */

/* The charge a program earns in so many turns, by how it thinks. */
static int charge_after(const char *body, int turns)
{
    static BotProgram bot;
    char code[400];
    Worktree wt;
    wt_init(&wt);
    snprintf(code, sizeof code, "void on_turn_started(void) { %s }\n", body);
    wt_write(&wt, "bot.c", code);
    CHECK(bot_build(&bot, &wt));
    match_restart(&match, &(MatchStart){.setup = {.size = 12}, .seed = 9}, 1);
    for (int i = 0; i < turns; i++) {
        match_play_turn(&match, &(Programs){.colony = &bot});
    }
    bot_free(&bot);
    wt_free(&wt);
    return match.arena.colony[SIDE_COLONY].charge;
}

static void test_thrift(void)
{
    const int much = charge_after("", 24);
    const int some = charge_after("for (int i = 0; i < 80; i++) { look(1, 1); }", 24);
    const int none = charge_after("for (int i = 0; i < 400; i++) { look(1, 1); }", 24);
    printf("  charge in 24 turns: %d, %d, %d\n", much, some, none);
    CHECK(much > some && some > none && none == 0);
}

/* --- what the program sees -------------------------------------------------------------------- */

static int32_t ask_side(Side side, const char *body)
{
    static BotProgram bot;
    char code[700];
    Worktree wt;
    wt_init(&wt);
    snprintf(code, sizeof code, "void on_turn_started(void) { }\nvoid on_colony_turn(void) { share(0, %s); }\n", body);
    wt_write(&wt, "bot.c", code);
    CHECK(bot_build(&bot, &wt));
    static TurnInput in;
    static BotReport reports[ARENA_MAX_UNITS];
    BotReport mind;
    bot_plan(&bot, &world, side, EVERY_PILOT, NULL, &in, reports, &mind);
    CHECK(!mind.failed);
    bot_free(&bot);
    wt_free(&wt);
    return world.colony[side].shared[0];
}

static int32_t ask(const char *body)
{
    return ask_side(SIDE_COLONY, body);
}

static void test_nearest_ties(void)
{
    arena_generate(&world, &(BattleSetup){.size = 12}, 9);
    for (int i = 0; i < COLONIES; i++) {
        Colony *c = &world.colony[i];
        c->nest_x = c->nest_y = 5;
        memset(c->seen, TILE_FLOOR, sizeof c->seen);
        c->seen[5][5] = c->seen[4][5] = c->seen[6][5] = TILE_CRUMBS;
    }
    CHECK(ask("nearest_y(CRUMBS)") == 4);
    CHECK(ask_side(SIDE_RIVAL, "nearest_y(CRUMBS)") == 6);
    world.colony[0].seen[0][5] = world.colony[0].seen[5][0] = TILE_WALL;
    CHECK(ask("nearest_x(WALL)") == -1);
    CHECK(ask("nearest_x(CRUMBS)*10 + nearest_y(CRUMBS)") == 54);
    CHECK(ask("nearest_y(CRUMBS) + nearest_x(WALL) + nearest_y(WALL)") == 2);
    world.colony[0].seen[4][5] = TILE_FLOOR;
    CHECK(ask("nearest_y(CRUMBS)*10 + nearest_x(CRUMBS)") == 65);
}

static void test_api(void)
{
    arena_generate(&world, &(BattleSetup){.size = 12, .pace = PACE_NORMAL}, 9);
    CHECK(ask("event()") == ROUND_CALM && ask("next_event()") == -1 && ask("round_left()") == world.round_every);
    world.forecast[SIDE_COLONY] = true;
    CHECK(ask("next_event()") == (int)world.next);
    world.colony[SIDE_COLONY].seen[5][5] = TILE_CRUMBS;
    CHECK(ask("nearest_x(CRUMBS)") >= 0);
    world.now = ROUND_JAMMING;
    CHECK(ask("nearest_x(CRUMBS)") == -1 && ask("look(nest_x(), nest_y())") == TILE_NEST);
    world.colony[SIDE_RIVAL].spell = SPELL_RUSH;
    CHECK(ask("rival_spell() == RUSH") == 1 && ask("spell_price(FORK)") == spell_price(&world, SIDE_COLONY, SPELL_FORK));
    CHECK(ask("shared(255)") == 0);
}

/* The map shows in the code: what does not work now is told by name. */
static void test_words(void)
{
    arena_generate(&world, &(BattleSetup){.size = 12, .pace = PACE_NORMAL}, 9);
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", "// nearest_x here is a comment\nvoid f(void) {\n    int x = nearest_x(CRUMBS);\n    gather(NORTH);\n}\n");
    RoundHit hit;
    CHECK(!round_hit(&wt, &world, &hit));
    world.now = ROUND_JAMMING;
    CHECK(round_hit(&wt, &world, &hit) && strcmp(hit.word, "nearest_x") == 0 && hit.line == 3 && hit.more == 0);
    world.now = ROUND_CALM;
    world.colony[SIDE_COLONY].spell = SPELL_RUSH;
    CHECK(round_hit(&wt, &world, &hit) && strcmp(hit.word, "gather") == 0 && hit.line == 4);
    int count;
    int plain;
    bot_words(&plain);
    round_words(&world, &count);
    CHECK(count == plain);
    for (int k = ROUND_CALM; k < ROUND_KINDS; k++) { /* every round has something to say */
        CHECK(round_name((RoundKind)k)[0] != 0 && round_advice((RoundKind)k)[0] != 0);
    }
    wt_free(&wt);
}

/* The programs in the handbook's pages about battles build. */
static void test_pages_build(void)
{
    static const char *const ids[] = {"ideias", "feiticos", "padroes", "padroes2", "eventos", "pecas"};
    static BotProgram bot;
    static char code[8192];
    for (int i = 0; i < 6; i++) {
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            const char *p = handbook_page(handbook_index(ids[i]))->body[lang];
            size_t n = 0;
            bool inside = false; /* the tables before the program are not code */
            for (; *p != 0; p += strcspn(p, "\n"), p += *p == '\n') {
                int len = (int)strcspn(p, "\n");
                bool starts = strncmp(p, "  void ", 7) == 0 || strncmp(p, "  int ", 6) == 0 || strncmp(p, "  enum ", 7) == 0;
                inside = strncmp(p, "  ", 2) == 0 && (inside || starts);
                if (inside) {
                    n += (size_t)snprintf(code + n, sizeof code - n, "%.*s\n", len, p);
                }
            }
            CHECK(n > 0);
            if (strstr(code, "on_turn_started") == NULL) {
                snprintf(code + n, sizeof code - n, "void on_turn_started(void) { }\n");
            }
            Worktree wt;
            wt_init(&wt);
            wt_write(&wt, "bot.c", code);
            bool built = bot_build(&bot, &wt);
            if (!built) {
                fprintf(stderr, "  page %s: line %d: %s\n", ids[i], bot.result.diag.line, bot.result.diag.msg);
            }
            CHECK(built);
            bot_free(&bot);
            wt_free(&wt);
        }
    }
}

/* --- levels ------------------------------------------------------------------------------------- */

static int play(Level level, uint32_t seed, int *stops)
{
    static BotProgram bots[COLONIES];
    for (int i = 0; i < COLONIES; i++) {
        Worktree wt;
        wt_init(&wt);
        rival_project(1, &wt);
        CHECK(bot_build(&bots[i], &wt));
        wt_free(&wt);
    }
    match_restart(&match, &(MatchStart){.setup = {.size = 12, .pace = PACE_WILD}, .seed = seed, .slips = level_rules(level)->slips}, 1);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &(Programs){.colony = &bots[0], .rival = &bots[1]});
        for (int i = 0; i < match.log.count; i++) {
            *stops += match.log.events[i].kind == EV_STUMBLED;
        }
    }
    static Arena again;
    match_state_at(&match, match.arena.turn, &again); /* the slips are part of the replay */
    CHECK(arena_hash(&again) == arena_hash(&match.arena));
    bot_free(&bots[0]);
    bot_free(&bots[1]);
    return arena_score(&match.arena, SIDE_COLONY) - arena_score(&match.arena, SIDE_RIVAL);
}

static void test_levels(void)
{
    int lead[LEVEL_COUNT] = {0};
    int stops[LEVEL_COUNT] = {0};
    for (int l = 0; l < LEVEL_COUNT; l++) {
        for (uint32_t seed = 1; seed <= 6; seed++) {
            lead[l] += play((Level)l, seed * 31337u, &stops[l]);
        }
    }
    CHECK(lead[LEVEL_BEGINNER] > lead[LEVEL_PURIST] && stops[LEVEL_BEGINNER] > stops[LEVEL_INTERMEDIATE] && stops[LEVEL_PURIST] == 0);

    CHECK(level_help(LEVEL_BEGINNER, HELP_QUESTION) == HELP_TELL && level_help(LEVEL_BEGINNER, HELP_NONE) == HELP_NONE);
    CHECK(level_help(LEVEL_INTERMEDIATE, HELP_HINT) == HELP_HINT && level_help(LEVEL_ADVANCED, HELP_HINT) == HELP_QUESTION);
    CHECK(level_help(LEVEL_PURIST, HELP_HINT) == HELP_NONE);

    CHECK(file_make_dir("test-rounds") && saves_init("test-rounds", "x", save_file_name));
    saves_delete(0);
    CHECK(level_now() == LEVEL_INTERMEDIATE && saves_create(0, "a", 1) && level_now() == LEVEL_INTERMEDIATE);
    level_set(LEVEL_PURIST);
    battles_forget();
    CHECK(battles()->setup.pace == PACE_NORMAL);
    battles()->setup.pace = PACE_WILD;
    battles_save();
    CHECK(saves_write(2) && saves_init("test-rounds", "x", save_file_name) && saves_open(0, 3));
    battles_forget();
    CHECK(level_now() == LEVEL_PURIST && battles()->setup.pace == PACE_WILD);
    battles_forget();
    CHECK(saves_delete(0));
    saves_close();
    saves_init(NULL, "", save_file_name);
}

void test_rounds(void)
{
    test_map_changes();
    test_round_rules();
    test_dig();
    test_pipe_and_inn();
    test_patterns();
    test_spell_bargains();
    test_thrift();
    test_api();
    test_nearest_ties();
    test_pages_build();
    test_words();
    test_levels();
}
