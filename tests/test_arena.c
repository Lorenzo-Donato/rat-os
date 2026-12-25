/* Rats: Arena: rules, conflicts, fog, the bot API and determinism. */
#include <stdlib.h>
#include <string.h>

#include "arena/arena.h"
#include "arena/bot.h"
#include "arena/scenarios.h"
#include "core/i18n.h"
#include "test.h"

static bool has_event(const ArenaLog *log, EventKind kind, int unit)
{
    for (int i = 0; i < log->count; i++) {
        if (log->events[i].kind == kind && (unit < 0 || log->events[i].unit == unit)) {
            return true;
        }
    }
    return false;
}

static const ArenaEvent *find_event(const ArenaLog *log, EventKind kind, int unit)
{
    for (int i = 0; i < log->count; i++) {
        if (log->events[i].kind == kind && (unit < 0 || log->events[i].unit == unit)) {
            return &log->events[i];
        }
    }
    return NULL;
}

static Intent move_to(int dir)
{
    Intent in = {ACT_MOVE, dir, 0, 0};
    return in;
}

/* A project with one file. */
static bool build_bot(BotProgram *p, const char *text)
{
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", text);
    bool ok = bot_build(p, &wt);
    wt_free(&wt);
    return ok;
}

/* Plays a whole match and returns the hash after every turn, chained. */
static uint32_t play(const char *bot_text, uint32_t seed, int turns, Arena *out)
{
    static BotProgram p;
    static BotReport reports[ARENA_MAX_UNITS];
    bot_init(&p);
    build_bot(&p, bot_text);
    arena_load(out, &scenario_migalhas, seed);
    ArenaLog log;
    memset(&log, 0, sizeof log);
    uint32_t chain = 0;
    for (int t = 0; t < turns && out->outcome == OUTCOME_RUNNING; t++) {
        bot_play_turn(&p, out, &log, reports);
        chain = chain * 31u + arena_hash(out);
    }
    bot_free(&p);
    return chain;
}

static const char *const small_rows[] = {
    "#######",
    "#N....#",
    "#.....#",
    "#.....#",
    "#######",
    NULL,
};

static const ArenaScenario small = {.id = "small", .rows = small_rows, .deposit_amount = 1, .goal_kind = GOAL_STORE,
                                     .goal = 99, .max_turns = 50, .bug_first_turn = 0, .bug_every = 1, .bug_max = 0};

static void test_rules(void)
{
    Arena a;
    ArenaLog log;
    Intent in[ARENA_MAX_UNITS];

    /* the first sector is 12 x 12 with three rats and a nest */
    CHECK(arena_load(&a, &scenario_migalhas, ARENA_DEFAULT_SEED));
    CHECK(a.w == 12 && a.h == 12 && a.unit_count == 3 && a.colony[SIDE_COLONY].nest_x == 1 && a.colony[SIDE_COLONY].nest_y == 1);
    CHECK(a.units[0].id == 1 && a.units[0].x == 3 && a.units[0].y == 1);
    CHECK(a.colony[SIDE_COLONY].seen[1][3] != TILE_UNKNOWN);     /* fog: the far corner is unknown */
    CHECK(a.colony[SIDE_COLONY].seen[10][10] == TILE_UNKNOWN && a.colony[SIDE_COLONY].seen[1][1] == TILE_NEST);

    /* two rats into the same cell: one goes, the other is told why */
    arena_load(&a, &small, 1);
    int r1 = 0;
    int r2 = 1;
    a.unit_count = 0;
    a.next_id = 1;
    Unit proto;
    memset(&proto, 0, sizeof proto);
    proto.side = SIDE_COLONY;
    proto.alive = true;
    proto.hp = proto.max_hp = 5;
    proto.cargo_max = 3;
    proto.attack = 1;
    for (int i = 0; i < 3; i++) {
        a.units[i] = proto;
        a.units[i].id = a.next_id++;
    }
    a.unit_count = 3;
    a.units[0].x = 2; a.units[0].y = 2;
    a.units[1].x = 4; a.units[1].y = 2;
    a.units[2].x = 5; a.units[2].y = 3;
    memset(in, 0, sizeof in);
    in[r1] = move_to(DIR_EAST);
    in[r2] = move_to(DIR_WEST);
    arena_resolve(&a, in, &log);
    CHECK((a.units[0].x == 3) != (a.units[1].x == 3));
    CHECK(has_event(&log, EV_COLLISION, 1) != has_event(&log, EV_COLLISION, 2));
    /* next turn the priority has rotated: the other one would win */
    int first_winner = a.units[0].x == 3 ? 1 : 2;
    a.units[0].x = 2;
    a.units[1].x = 4;
    arena_resolve(&a, in, &log);
    CHECK((a.units[0].x == 3 ? 1 : 2) != first_winner);
    a.units[0].x = 2;
    a.units[1].x = 4;

    /* swapping is not allowed either */
    a.units[1].x = 3;
    memset(in, 0, sizeof in);
    in[0] = move_to(DIR_EAST);
    in[1] = move_to(DIR_WEST);
    arena_resolve(&a, in, &log);
    CHECK(a.units[0].x == 2 && a.units[1].x == 3 && has_event(&log, EV_SWAP, 1));

    /* a line moving together moves; one that stays blocks the one behind */
    memset(in, 0, sizeof in);
    in[0] = move_to(DIR_EAST);
    in[1] = move_to(DIR_EAST);
    arena_resolve(&a, in, &log);
    CHECK(a.units[0].x == 3 && a.units[1].x == 4);
    memset(in, 0, sizeof in);
    in[0] = move_to(DIR_EAST);
    arena_resolve(&a, in, &log);
    CHECK(a.units[0].x == 3);
    const ArenaEvent *blocked = find_event(&log, EV_BLOCKED, 1);
    CHECK(blocked != NULL && blocked->other == 2);

    /* refused actions say why, with the line that asked */
    memset(in, 0, sizeof in);
    in[2].kind = ACT_MOVE;
    in[2].dir = DIR_SOUTH;
    in[2].line = 42;
    in[1].kind = ACT_DROP;
    in[1].dir = DIR_NORTH;
    in[0].kind = ACT_MOVE;
    in[0].dir = 9;
    arena_resolve(&a, in, &log);
    const ArenaEvent *wall = find_event(&log, EV_INVALID, 3);
    CHECK(wall != NULL && wall->value == REFUSE_WALL && wall->line == 42);
    const ArenaEvent *drop = find_event(&log, EV_INVALID, 2);
    CHECK(drop != NULL && drop->value == REFUSE_NOT_NEST);
    const ArenaEvent *bad = find_event(&log, EV_INVALID, 1);
    CHECK(bad != NULL && bad->value == REFUSE_BAD_DIR);
    CHECK(a.units[2].invalid == 1);
    char text[256];
    i18n_set_lang(LANG_PT);
    arena_event_text(&a, wall, text, sizeof text);
    CHECK(strstr(text, "linha 42") != NULL && strstr(text, "parede") != NULL);
    i18n_set_lang(LANG_EN);
    arena_event_text(&a, wall, text, sizeof text);
    CHECK(strstr(text, "line 42") != NULL && strstr(text, "wall") != NULL);
    i18n_set_lang(LANG_PT);

    memset(in, 0, sizeof in);
    in[0] = (Intent){ACT_DROP, -1, 12, 0};
    arena_resolve(&a, in, &log);
    bad = find_event(&log, EV_INVALID, 1);
    CHECK(bad && bad->other == -1 && bad->line == 12);
    if (bad) {
        arena_refusal_text(&a, bad, text, sizeof text);
        CHECK(strstr(text, "d >= 0") != NULL);
    }

    /* a deposit with one byte and two gatherers: the winner rotates */
    int winners[2] = {0, 0};
    for (int round = 0; round < 2; round++) {
        arena_load(&a, &small, 1);
        a.turn = round;
        a.tile[2][3] = TILE_CRUMBS;
        a.amount[2][3] = 1;
        a.unit_count = 2;
        a.units[0] = proto; a.units[0].id = 1; a.units[0].x = 2; a.units[0].y = 2;
        a.units[1] = proto; a.units[1].id = 2; a.units[1].x = 4; a.units[1].y = 2;
        memset(in, 0, sizeof in);
        in[0].kind = ACT_GATHER; in[0].dir = DIR_EAST;
        in[1].kind = ACT_GATHER; in[1].dir = DIR_WEST;
        arena_resolve(&a, in, &log);
        CHECK(a.units[0].cargo + a.units[1].cargo == 1);
        CHECK(has_event(&log, EV_CONTESTED, -1) && has_event(&log, EV_DEPLETED, -1));
        CHECK(a.tile[2][3] == TILE_FLOOR);
        winners[round] = a.units[0].cargo == 1 ? 1 : 2;
    }
    CHECK(winners[0] != winners[1]);

    /* delivering to the nest stores the bytes; a full load is refused */
    arena_load(&a, &small, 1);
    a.unit_count = 1;
    a.units[0] = proto; a.units[0].id = 1; a.units[0].x = 2; a.units[0].y = 1; a.units[0].cargo = 3;
    memset(in, 0, sizeof in);
    in[0].kind = ACT_DROP; in[0].dir = DIR_WEST;
    arena_resolve(&a, in, &log);
    CHECK(a.colony[SIDE_COLONY].stored == 3 && a.units[0].cargo == 0 && has_event(&log, EV_DELIVERED, 1));

    /* bites land together: two units that bite each other both lose health */
    arena_load(&a, &small, 1);
    a.unit_count = 2;
    a.units[0] = proto; a.units[0].id = 1; a.units[0].x = 2; a.units[0].y = 2;
    a.units[1] = proto; a.units[1].id = 2; a.units[1].x = 3; a.units[1].y = 2;
    a.units[1].side = SIDE_BUGS; a.units[1].hp = 1;
    memset(in, 0, sizeof in);
    in[0].kind = ACT_ATTACK; in[0].dir = DIR_EAST;
    in[1].kind = ACT_ATTACK; in[1].dir = DIR_WEST;
    arena_resolve(&a, in, &log);
    CHECK(!a.units[1].alive && a.units[0].hp == 4 && has_event(&log, EV_DIED, 2));
    /* a rat cannot bite a rat */
    a.units[1] = proto; a.units[1].id = 3; a.units[1].x = 3; a.units[1].y = 2;
    memset(in, 0, sizeof in);
    in[0].kind = ACT_ATTACK; in[0].dir = DIR_EAST;
    arena_resolve(&a, in, &log);
    CHECK(find_event(&log, EV_INVALID, 1) != NULL && find_event(&log, EV_INVALID, 1)->value == REFUSE_FRIENDLY);

    /* the match ends with an outcome event and stops changing */
    arena_load(&a, &small, 1);
    a.max_turns = 1;
    memset(in, 0, sizeof in);
    arena_resolve(&a, in, &log);
    CHECK(a.outcome == OUTCOME_LOST_COLONY || a.outcome == OUTCOME_LOST_TIME);
    int turn = a.turn;
    arena_resolve(&a, in, &log);
    CHECK(a.turn == turn && log.count == 0);
}

static const char *const bug_rows[] = {
    "########",
    "#N....b#",
    "#.r....#",
    "########",
    NULL,
};

static const ArenaScenario bug_test = {.id = "bugs", .rows = bug_rows, .deposit_amount = 1, .goal_kind = GOAL_STORE,
                                        .goal = 99, .max_turns = 200, .bug_first_turn = 1, .bug_every = 50, .bug_max = 1};

static void test_bugs(void)
{
    Arena a;
    ArenaLog log;
    Intent in[ARENA_MAX_UNITS];
    CHECK(arena_load(&a, &bug_test, 3));
    memset(in, 0, sizeof in);
    arena_resolve(&a, in, &log);
    CHECK(has_event(&log, EV_SPAWNED, -1) && a.unit_count == 2 && a.units[1].side == SIDE_BUGS);
    /* the bug walks to the rat and bites; the colony sees it coming */
    bool bitten = false;
    bool seen = false;
    for (int t = 0; t < 30 && !bitten; t++) {
        memset(in, 0, sizeof in);
        arena_bug_intents(&a, in);
        arena_resolve(&a, in, &log);
        seen = seen || has_event(&log, EV_ENEMY_SEEN, -1);
        bitten = a.units[0].hp < a.units[0].max_hp;
        CHECK((arena_log_triggers(&a, &log) & STOP_DAMAGE) == (bitten ? STOP_DAMAGE : 0u));
    }
    CHECK(bitten && seen);
}

static void test_bot_api(void)
{
    static BotProgram p;
    static BotReport rep[ARENA_MAX_UNITS];
    Arena a;
    ArenaLog log;

    /* the starter project builds, and a missing entry point is explained */
    bot_init(&p);
    CHECK(build_bot(&p, arena_starter_bot));
    CHECK(p.has[CB_TURN_STARTED] && !p.has[CB_TURN_ENDED] && p.file_count == 1);
    CHECK(!build_bot(&p, "int main(void) { return 0; }\n"));
    CHECK(strstr(p.result.diag.msg, "on_turn_started") != NULL);

    /* a compile error names the file and line */
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", "#include \"logic.h\"\nvoid on_turn_started(void) { move(pick()); }\n");
    wt_mkdir(&wt, "include");
    wt_write(&wt, "include/logic.h", "int pick(void);\n");
    wt_mkdir(&wt, "src");
    wt_write(&wt, "src/logic.c", "int pick(void) {\n  return EAST\n}\n");
    wt_mkdir(&wt, "tests");
    wt_write(&wt, "tests/broken.c", "this is not C");
    CHECK(!bot_build(&p, &wt));
    CHECK(strcmp(p.result.diag.file, "src/logic.c") == 0 && p.result.diag.line == 3);
    /* fixed, the multi-file project builds and tests/ is left out */
    wt_write(&wt, "src/logic.c", "int pick(void) {\n  return EAST;\n}\n");
    CHECK(bot_build(&p, &wt) && p.file_count == 3);
    /* the build keeps its own copy: editing the tree does not change it */
    wt_write(&wt, "src/logic.c", "garbage");
    arena_load(&a, &scenario_migalhas, 1);
    memset(&log, 0, sizeof log);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(a.units[0].x == 4 && rep[0].intent.kind == ACT_MOVE && rep[0].intent.line == 2);
    wt_free(&wt);

    /* fog: the program cannot read what the colony has not seen */
    CHECK(build_bot(&p,
        "void on_turn_started(void) {\n"
        "  printf(\"%d %d %d %d\", look(10, 10), look(1, 1), unit_at(10, 10), crumbs(9, 1));\n"
        "}\n"));
    arena_load(&a, &scenario_migalhas, 1);
    memset(&log, 0, sizeof log);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(strcmp(rep[0].output, "-1 3 -1 -1") == 0);

    /* one action per turn: the second is ignored and counted */
    CHECK(build_bot(&p, "void on_turn_started(void) {\n  move(EAST);\n  move(SOUTH);\n}\n"));
    arena_load(&a, &scenario_migalhas, 1);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(rep[0].ignored == 1 && rep[0].ignored_line == 3 && a.units[0].x == 4 && a.units[0].y == 1);

    /* memory survives between turns, and only through the engine */
    CHECK(build_bot(&p,
        "void on_turn_started(void) {\n"
        "  remember(0, recall(0) + 1);\n"
        "  printf(\"%d\", recall(0));\n"
        "}\n"));
    arena_load(&a, &scenario_migalhas, 1);
    memset(&log, 0, sizeof log);
    for (int t = 0; t < 3; t++) {
        bot_play_turn(&p, &a, &log, rep);
    }
    CHECK(rep[0].personal[0].valid && rep[0].personal[0].after == 3);
    CHECK(rep[0].personal[1].valid && rep[0].personal[1].before == 2 && rep[0].personal[1].after == 3);
    CHECK(strcmp(rep[0].output, "3") == 0 && a.units[0].memory[0] == 3);
    CHECK(build_bot(&p, "void on_turn_started(void) { share(7, shared(7) + 3); }\n"));
    arena_load(&a, &scenario_migalhas, 1);
    memset(&log, 0, sizeof log);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(rep[0].unit_id == a.units[0].id && rep[0].board[0].valid && rep[0].board[0].slot == 7);
    CHECK(rep[0].board[1].valid && rep[0].board[1].before == 0 && rep[0].board[1].after == 3);
    CHECK(!rep[0].personal[1].valid);
    /* the monitor's watch of a memory region sees the access */
    bool shared;
    int slot, unit;
    CHECK(build_bot(&p, "void on_turn_started(void) { remember(0, 3); }"));
    arena_load(&a, &scenario_migalhas, 1);
    bot_watch_reset();
    bot_watch_add(false, 0, 0);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(bot_watch_hit(&shared, &slot, &unit) && !shared && slot == 0 && unit >= 0);
    bot_watch_reset();
    bot_watch_add(true, 9, 9);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(!bot_watch_hit(&shared, &slot, &unit));
    CHECK(build_bot(&p, "void on_turn_started(void) { share(9, 1); }"));
    arena_load(&a, &scenario_migalhas, 1);
    bot_watch_reset();
    bot_watch_add(true, 9, 9);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(bot_watch_hit(&shared, &slot, &unit) && shared && slot == 9);
    CHECK(build_bot(&p, "void on_turn_started(void) { remember(8, 1); }\n"));
    bot_play_turn(&p, &a, &log, rep);
    CHECK(rep[0].failed && strstr(rep[0].error.msg, "0 a 7") != NULL);

    /* a crash or a runaway loop stops that rat only, and is reported */
    CHECK(build_bot(&p,
        "void on_turn_started(void) {\n"
        "  if (my_id() == 2) { while (1) { } }\n"
        "  if (my_id() == 3) { int z = 0; printf(\"%d\", 1 / z); }\n"
        "  move(EAST);\n"
        "}\n"));
    arena_load(&a, &scenario_migalhas, 1);
    memset(&log, 0, sizeof log);
    bot_play_turn(&p, &a, &log, rep);
    CHECK(!rep[0].failed && a.units[0].x == 4);
    CHECK(rep[1].failed && strstr(rep[1].error.msg, "passos") != NULL && rep[1].steps >= BOT_STEP_BUDGET);
    CHECK(rep[2].failed && rep[2].error.line == 3 && a.units[2].x == 2);
    CHECK(has_event(&log, EV_SCRIPT_ERROR, 2) && has_event(&log, EV_SCRIPT_ERROR, 3));
    CHECK(arena_log_triggers(&a, &log) & STOP_ERROR);

    /* events reach the callbacks on the next turn */
    CHECK(build_bot(&p,
        "void on_route_blocked(int dir) { printf(\"blocked %d \", dir); move(SOUTH); }\n"
        "void on_turn_ended(void) { remember(1, turn()); move(EAST); }\n"
        "void on_turn_started(void) { if (my_id() == 2) move(WEST); }\n"));
    CHECK(p.has[CB_ROUTE_BLOCKED] && p.has[CB_TURN_ENDED]);
    arena_load(&a, &scenario_migalhas, 1);
    memset(&log, 0, sizeof log);
    bot_play_turn(&p, &a, &log, rep);   /* rat 2 walks into the west wall */
    CHECK(has_event(&log, EV_INVALID, 2));
    CHECK(a.units[1].memory[1] == 2 && rep[1].ignored == 1);  /* actions after the turn are ignored */
    bot_play_turn(&p, &a, &log, rep);
    CHECK(strstr(rep[1].output, "blocked 3") != NULL && strstr(rep[1].called, "on_route_blocked") != NULL);
    CHECK(a.units[1].y == 3);  /* the handler acted first */

    bot_free(&p);
}

/* Returns a new string with the first `old` in text replaced. */
static char *replace_once(const char *text, const char *old, const char *with)
{
    const char *at = strstr(text, old);
    if (at == NULL) {
        return NULL;
    }
    size_t head = (size_t)(at - text);
    char *out = malloc(strlen(text) + strlen(with) + 1);
    memcpy(out, text, head);
    strcpy(out + head, with);
    strcat(out, at + strlen(old));
    return out;
}

static const char *const return_home =
    "    if (my_cargo() == cargo_max()) {\n"
    "        int n = neighbor(NEST);\n"
    "        if (n >= 0) {\n"
    "            drop(n);\n"
    "            return;\n"
    "        }\n"
    "        int h = step_toward(nest_x(), nest_y());\n"
    "        if (h >= 0) {\n"
    "            move(h);\n"
    "            return;\n"
    "        }\n"
    "    }\n";

static const char *const detour =
    "/* Um passo até (tx, ty); quando o caminho reto falha, contorna\n"
    " * seguindo a parede com a mão direita, lembrando a direção. */\n"
    "int step_toward(int tx, int ty) {\n"
    "    int d = recall(0);\n"
    "    if (d == 0) {\n"
    "        int s = straight(tx, ty);\n"
    "        if (s >= 0) return s;\n"
    "        if (ty == my_y()) {\n"
    "            if (free_cell(my_x(), my_y() - 1)) { remember(0, 1 + NORTH); remember(1, 0); return NORTH; }\n"
    "            if (free_cell(my_x(), my_y() + 1)) { remember(0, 1 + SOUTH); remember(1, 0); return SOUTH; }\n"
    "        } else {\n"
    "            if (free_cell(my_x() + 1, my_y())) { remember(0, 1 + EAST); remember(1, 0); return EAST; }\n"
    "            if (free_cell(my_x() - 1, my_y())) { remember(0, 1 + WEST); remember(1, 0); return WEST; }\n"
    "        }\n"
    "        return -1;\n"
    "    }\n"
    "    remember(1, recall(1) + 1);\n"
    "    if (recall(1) > 2) {\n"
    "        remember(0, 0);\n"
    "        int s = straight(tx, ty);\n"
    "        if (s >= 0) return s;\n"
    "    }\n"
    "    int dir = d - 1;\n"
    "    if (free_cell(my_x() + dx(dir), my_y() + dy(dir))) return dir;\n"
    "    remember(0, 0);\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {";

/* The first sector is a progression: the starter as given stores
 * nothing; finishing its TODO wins with the deposits in the open, with no
 * algorithm the trail has not taught yet; walking around walls (one of
 * many ways) wins too. Same seed, same match. */
static uint64_t revision_of(const Worktree *wt)
{
    static BotProgram p;
    bot_init(&p);
    bot_build(&p, wt);
    uint64_t r = p.revision;
    bot_free(&p);
    return r;
}

/* Any change to what is compiled gives another revision; nothing else does. */
static void test_revision(void)
{
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", "void on_turn_started(void) { }\n");
    uint64_t first = revision_of(&wt);
    CHECK(first != 0 && revision_of(&wt) == first);
    wt_write(&wt, "notas.txt", "x");
    wt_mkdir(&wt, "tests");
    wt_write(&wt, "tests/a.c", "x");
    CHECK(revision_of(&wt) == first);
    wt_write(&wt, "util.h", "");
    uint64_t second = revision_of(&wt);
    CHECK(second != first);
    wt_move(&wt, "util.h", "outro.h");
    CHECK(revision_of(&wt) != second);
    wt_move(&wt, "outro.h", "util.h");
    CHECK(revision_of(&wt) == second);
    wt_remove(&wt, "util.h", false);
    CHECK(revision_of(&wt) == first);
    wt_write(&wt, "bot.c", "void on_turn_started(void) {  }\n");
    CHECK(revision_of(&wt) != first);
    wt_free(&wt);
}

static void test_determinism(void)
{
    static Arena a1;
    static Arena a2;
    uint32_t h1 = play(arena_starter_bot, ARENA_DEFAULT_SEED, 200, &a1);
    uint32_t h2 = play(arena_starter_bot, ARENA_DEFAULT_SEED, 200, &a2);
    CHECK(h1 == h2 && arena_hash(&a1) == arena_hash(&a2));
    CHECK(a1.colony[SIDE_COLONY].stored == 0 && a1.outcome == OUTCOME_LOST_TIME);

    /* Replace only the TODO line, leaving the entire collection branch intact. */
    char *english = replace_once(arena_starter_bot_en, "    // TODO: when cheeks are full, that is when\n", return_home);
    CHECK(english != NULL);
    if (english != NULL) {
        play(english, ARENA_DEFAULT_SEED, 160, &a2);
        CHECK(a2.outcome == OUTCOME_WON && a2.colony[SIDE_COLONY].stored >= 12);
        free(english);
    }
    char *fixed = replace_once(arena_starter_bot, "    // TODO: com a carga cheia, isto é, quando\n", return_home);
    CHECK(fixed != NULL);
    if (fixed == NULL) return;
    uint32_t s1 = play(fixed, ARENA_DEFAULT_SEED, 200, &a1);
    uint32_t s2 = play(fixed, ARENA_DEFAULT_SEED, 200, &a2);
    CHECK(s1 == s2);
    const int todo = a1.turn;
    CHECK(a1.outcome == OUTCOME_WON && a1.colony[SIDE_COLONY].stored >= a1.goal);
    for (uint32_t seed = 1; seed <= 24; seed++) { /* in any match, and not by luck */
        play(fixed, seed, 200, &a1);
        CHECK(a1.outcome == OUTCOME_WON);
    }

    char *renamed = replace_once(fixed, "int step_toward(int tx, int ty) {", "int straight(int tx, int ty) {");
    char *smart = renamed != NULL ? replace_once(renamed, "void on_turn_started(void) {", detour) : NULL;
    CHECK(smart != NULL);
    if (smart != NULL) {
        play(smart, ARENA_DEFAULT_SEED, 200, &a1);
        CHECK(a1.outcome == OUTCOME_WON);
        printf("  arena: starter 0, TODO done wins on turn %d, detour on turn %d\n", todo, a1.turn);
    }
    free(smart);
    free(renamed);
    free(fixed);
}

void test_arena(void)
{
    test_rules();
    test_bugs();
    test_bot_api();
    test_revision();
    test_determinism();
}
