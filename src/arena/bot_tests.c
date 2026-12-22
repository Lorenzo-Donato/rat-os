#include "arena/bot_tests.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot_api.h"
#include "arena/rules.h"
#include "vm/messages.h"

#define FOLDER "tests/"

static const char *const room_rows[] = {
    "############", "#N.........#", "#..........#", "#..........#", "#..........#", "#....r.....#",
    "#..........#", "#..........#", "#..........#", "#..........#", "#..........#", "############", NULL,
};

static const ArenaScenario room_scenario = {
    .id = "testes", .rows = room_rows, .goal_kind = GOAL_STORE, .goal = ARENA_MAX_W, .max_turns = 10000,
};

/* What a test is playing with. */
typedef struct {
    Arena arena;
    Intent intent;
    ColonyOrder order;
    BotReport report;
    int expects;
} Room;

static Room room;

/* --- what only tests may call ------------------------------------------------------ */

static void check_place(const char *fn, int32_t x, int32_t y)
{
    if (!arena_in_bounds(&room.arena, x, y)) {
        vm_host_fail("%s(%d, %d): a sala de testes vai de 0 a %d", fn, x, y, room.arena.w - 1);
    }
}

static int32_t put_tile(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    check_place("put_tile", args[0], args[1]);
    if (args[2] != TILE_FLOOR && args[2] != TILE_WALL) {
        vm_host_fail("put_tile só põe FLOOR ou WALL; para migalhas, use put_crumbs");
    }
    if (room.arena.tile[args[1]][args[0]] == TILE_NEST) {
        vm_host_fail("o ninho da sala de testes fica em (%d, %d)", args[0], args[1]);
    }
    room.arena.tile[args[1]][args[0]] = (int8_t)args[2];
    arena_update_vision(&room.arena);
    bot_current.nearest.valid = false;
    return 0;
}

static int32_t put_crumbs(void *ctx, const int32_t *args, int argc)
{
    const int32_t floor_there[3] = {args[0], args[1], TILE_FLOOR};
    put_tile(ctx, floor_there, argc);
    if (args[2] < 1 || args[2] > 255) {
        vm_host_fail("um depósito tem de 1 a %d bytes", 255);
    }
    room.arena.tile[args[1]][args[0]] = TILE_CRUMBS;
    room.arena.amount[args[1]][args[0]] = (uint8_t)args[2];
    arena_update_vision(&room.arena);
    bot_current.nearest.valid = false;
    return 0;
}

static int32_t put_rat(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    Unit *rat = &room.arena.units[0];
    check_place("put_rat", args[0], args[1]);
    if (args[2] < 0 || args[2] > rat->cargo_max) {
        vm_host_fail("o rato carrega de 0 a %d bytes", rat->cargo_max);
    }
    rat->x = args[0];
    rat->y = args[1];
    rat->cargo = args[2];
    arena_update_vision(&room.arena);
    bot_current.nearest.valid = false;
    return 0;
}

static int32_t put_enemy(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    check_place("put_enemy", args[0], args[1]);
    if (arena_add_unit(&room.arena, SIDE_BUGS, KIND_NONE, args[0], args[1]) < 0) {
        vm_host_fail("não cabem mais insetos na sala de testes");
    }
    return 0;
}

static int32_t asked(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)args; (void)argc;
    return (int32_t)room.intent.kind;
}

static int32_t asked_dir(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)args; (void)argc;
    return room.intent.kind == ACT_NONE ? -1 : room.intent.dir;
}

static int32_t play_turn(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)args; (void)argc;
    static ArenaLog log;
    TurnInput in;
    memset(&in, 0, sizeof in);
    in.intents[0] = room.intent;
    arena_bug_intents(&room.arena, in.intents);
    arena_resolve_turn(&room.arena, &in, &log);
    bot_current.nearest.valid = false;
    memset(&room.intent, 0, sizeof room.intent);
    return 0;
}

static int32_t expect(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    room.expects++;
    if (args[0] == 0) {
        vm_host_fail("isto devia ser verdade, e é falso");
    }
    return 0;
}

static int32_t expect_equal(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    room.expects++;
    if (args[0] != args[1]) {
        vm_host_fail("veio %d, e devia ser %d", args[0], args[1]);
    }
    return 0;
}

static const VmHostFunc extra[] = {
    {"put_tile", 3, true, put_tile}, {"put_crumbs", 3, true, put_crumbs}, {"put_rat", 3, true, put_rat},
    {"put_enemy", 2, true, put_enemy}, {"asked", 0, false, asked}, {"asked_dir", 0, false, asked_dir},
    {"play_turn", 0, true, play_turn}, {"expect", 1, true, expect}, {"expect_equal", 2, true, expect_equal},
};

static const VmConst extra_consts[] = {
    {"NOTHING", ACT_NONE}, {"MOVE", ACT_MOVE}, {"GATHER", ACT_GATHER}, {"DROP", ACT_DROP},
    {"ATTACK", ACT_ATTACK}, {"BUILD", ACT_BUILD}, {"REPAIR", ACT_REPAIR}, {"REINFORCE", ACT_REINFORCE},
};

/* The game's API and the tests' own, in one table. */
static const VmHost *test_host(void)
{
    static VmHostFunc funcs[BOT_HOST_CAPACITY + sizeof extra / sizeof extra[0]];
    static VmConst consts[BOT_HOST_CAPACITY + sizeof extra_consts / sizeof extra_consts[0]];
    static VmHost host;
    const int more = (int)(sizeof extra / sizeof extra[0]);
    const int more_consts = (int)(sizeof extra_consts / sizeof extra_consts[0]);
    memcpy(funcs, bot_host.funcs, sizeof funcs[0] * (size_t)bot_host.func_count);
    memcpy(funcs + bot_host.func_count, extra, sizeof extra);
    memcpy(consts, bot_host.consts, sizeof consts[0] * (size_t)bot_host.const_count);
    memcpy(consts + bot_host.const_count, extra_consts, sizeof extra_consts);
    host = (VmHost){funcs, bot_host.func_count + more, consts, bot_host.const_count + more_consts, bot_host.ctx, bot_host.firm};
    return &host;
}

/* --- running ------------------------------------------------------------------------- */

static bool in_tests(const char *path)
{
    return strncmp(path, FOLDER, strlen(FOLDER)) == 0 && bot_is_source(path + strlen(FOLDER));
}

static int compile(const Worktree *wt, VmResult *result, BotTests *out)
{
    VmFile files[VM_MAX_FILES + 1];
    int count = 0;
    bool any = false;
    for (int i = 0; i < wt->count && count <= VM_MAX_FILES; i++) {
        const WtNode *n = &wt->nodes[i];
        if (!n->is_dir && (bot_is_source(n->path) || in_tests(n->path))) {
            any = any || in_tests(n->path);
            files[count++] = (VmFile){n->path, n->text};
        }
    }
    out->built = !any;
    if (!any) {
        return 0;
    }
    int program = vm_compile(files, count, test_host(), result);
    out->built = program != 0;
    out->error = result->diag;
    return program;
}

static void set_room(void)
{
    memset(&room, 0, sizeof room);
    arena_load(&room.arena, &room_scenario, 1);
    static int ordered_in;
    bot_current = (BotCtx){&room.arena, 0, SIDE_COLONY, &room.intent, &room.order, &ordered_in, &room.report, true, {0}, NULL};
}

static void run_one(int program, const VmFunction *fn, VmResult *result, BotTest *t)
{
    snprintf(t->name, sizeof t->name, "%s", fn->name);
    t->passed = false;
    if (fn->params != 0 || fn->returns) {
        snprintf(t->why.msg, sizeof t->why.msg, vm_text("um teste é 'void %s(void)': quem diz se deu certo é expect()"), fn->name);
        snprintf(t->why.file, sizeof t->why.file, "%s", fn->file);
        t->why.line = fn->line;
        return;
    }
    set_room();
    vm_call(program, fn->name, NULL, 0, BOT_TEST_STEPS, result);
    t->passed = result->ok && room.expects > 0;
    t->why = result->diag;
    if (result->ok && room.expects == 0) {
        snprintf(t->why.msg, sizeof t->why.msg, "%s", vm_text("este teste não confere nada: falta um expect()"));
        snprintf(t->why.file, sizeof t->why.file, "%s", fn->file);
        t->why.line = fn->line;
    }
}

void bot_tests_run(const Worktree *wt, BotTests *out)
{
    static VmResult result;
    memset(out, 0, sizeof *out);
    int program = compile(wt, &result, out);
    VmFunction fn;
    for (int i = 0; program != 0 && out->count < BOT_TESTS_MAX && vm_function_at(program, i, &fn); i++) {
        if (!fn.is_static && strncmp(fn.name, "test_", 5) == 0 && in_tests(fn.file)) {
            BotTest *t = &out->at[out->count++];
            run_one(program, &fn, &result, t);
            out->passed += t->passed;
        }
    }
    bot_current.arena = NULL;
}
