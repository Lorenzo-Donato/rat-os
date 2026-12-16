#include "arena/bot.h"

#include <stdio.h>
#include <string.h>

#include "vm/messages.h"

/* What a host function needs to answer for one rat. */
typedef struct {
    Arena *arena;
    int index;
    Intent *intent;
    BotReport *report;
    bool may_act;
} BotCtx;

static const char *const callback_names[CB_COUNT] = {
    "on_enemy_detected", "on_resource_depleted", "on_unit_damaged", "on_route_blocked",
    "on_inventory_full", "on_turn_started", "on_turn_ended",
};

const char *bot_callback_name(Callback cb)
{
    return cb >= 0 && cb < CB_COUNT ? callback_names[cb] : "";
}

static const Unit *me(const BotCtx *c)
{
    return &c->arena->units[c->index];
}

/* --- reading the world ------------------------------------------------------- */

static int32_t api_my_id(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->id;
}

static int32_t api_my_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->x;
}

static int32_t api_my_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->y;
}

static int32_t api_my_hp(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->hp;
}

static int32_t api_my_cargo(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->cargo;
}

static int32_t api_cargo_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->cargo_max;
}

static int32_t api_turn(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->turn + 1;  /* the turn being decided */
}

static int32_t api_map_width(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->w;
}

static int32_t api_map_height(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->h;
}

static int32_t api_nest_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->nest_x;
}

static int32_t api_nest_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->nest_y;
}

static int32_t api_stored(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->stored;
}

static int32_t api_goal(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->goal;
}

/* The tile as the colony remembers it. Off the map reads as a wall. */
static int32_t api_look(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1])) {
        return TILE_WALL;
    }
    return a->seen[args[1]][args[0]];
}

/* Bytes left in a deposit the colony can see now; -1 if it cannot. */
static int32_t api_crumbs(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !a->visible[args[1]][args[0]]) {
        return -1;
    }
    return a->tile[args[1]][args[0]] == TILE_CRUMBS ? a->amount[args[1]][args[0]] : 0;
}

enum { WHO_UNKNOWN = -1, WHO_NOBODY = 0, WHO_ALLY = 1, WHO_ENEMY = 2 };

static int32_t api_unit_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !a->visible[args[1]][args[0]]) {
        return WHO_UNKNOWN;
    }
    int u = arena_unit_at(a, args[0], args[1]);
    if (u < 0) {
        return WHO_NOBODY;
    }
    return a->units[u].side == SIDE_COLONY ? WHO_ALLY : WHO_ENEMY;
}

/* --- acting ------------------------------------------------------------------ */

static bool named_after(const VmSnapshot *m, int i)
{
    for (int k = i + 1; k < m->object_count; k++) {
        if (strcmp(m->objects[k].name, m->objects[i].name) == 0) {
            return true;
        }
    }
    return false;
}

/* Writes the plain variables alive now, innermost first. One hidden by
 * another of the same name is left out, and so is one without a value. */
static void note_variables(const VmSnapshot *m, char *out, size_t size)
{
    out[0] = 0;
    for (int i = m->object_count - 1; i >= 0; i--) {
        const VmObject *o = &m->objects[i];
        bool plain = !o->heap && !o->pointers && o->cells == 1 && o->shown == 1;
        if (!plain || !m->written[o->first] || named_after(m, i)) {
            continue;
        }
        char item[VM_LABEL_BYTES + 16];
        int n = snprintf(item, sizeof item, "%s%s=%d", out[0] != 0 ? "  " : "", o->name, (int)m->cells[o->first]);
        size_t used = strlen(out);
        if (used + (size_t)n + 1 > size) {
            return;
        }
        memcpy(out + used, item, (size_t)n + 1);
    }
}

/* Adds the steps of a call to the rat's turn, while they fit. */
static void note_trail(BotReport *rep, const VmResult *run)
{
    for (int i = 0; i < run->trace_count && rep->trail_count < BOT_TRAIL; i++) {
        BotStep *s = &rep->trail[rep->trail_count++];
        s->file = (int16_t)run->trace[i].file;
        s->line = (int16_t)run->trace[i].line;
        note_variables(&run->trace[i], s->vars, sizeof s->vars);
    }
}

static int32_t act(void *ctx, ActionKind kind, int dir)
{
    BotCtx *c = ctx;
    if (!c->may_act || c->intent->kind != ACT_NONE) {
        if (c->report->ignored == 0) {
            c->report->ignored_line = vm_host_line();
        }
        c->report->ignored++;
        return 0;
    }
    c->intent->kind = kind;
    c->intent->dir = dir;
    c->intent->line = vm_host_line();
    VmSnapshot now;
    vm_host_memory(&now);
    note_variables(&now, c->report->seen, sizeof c->report->seen);
    return 0;
}

static int32_t api_move(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_MOVE, args[0]);
}

static int32_t api_gather(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_GATHER, args[0]);
}

static int32_t api_drop(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DROP, args[0]);
}

static int32_t api_attack(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_ATTACK, args[0]);
}

/* --- memory between turns -------------------------------------------------------- */

static void check_slot(int32_t slot, const char *fn)
{
    if (slot < 0 || slot >= ARENA_MEMORY) {
        vm_host_fail("%s(%d): a memória do rato tem %d posições, de 0 a %d", fn, slot, ARENA_MEMORY, ARENA_MEMORY - 1);
    }
}

static int32_t api_recall(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(args[0], "recall");
    return me(ctx)->memory[args[0]];
}

static int32_t api_remember(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(args[0], "remember");
    BotCtx *c = ctx;
    c->arena->units[c->index].memory[args[0]] = args[1];
    return 0;
}

static const VmHostFunc api[] = {
    {"my_id", 0, false, api_my_id},
    {"my_x", 0, false, api_my_x},
    {"my_y", 0, false, api_my_y},
    {"my_hp", 0, false, api_my_hp},
    {"my_cargo", 0, false, api_my_cargo},
    {"cargo_max", 0, false, api_cargo_max},
    {"turn", 0, false, api_turn},
    {"map_width", 0, false, api_map_width},
    {"map_height", 0, false, api_map_height},
    {"nest_x", 0, false, api_nest_x},
    {"nest_y", 0, false, api_nest_y},
    {"stored", 0, false, api_stored},
    {"goal", 0, false, api_goal},
    {"look", 2, false, api_look},
    {"crumbs", 2, false, api_crumbs},
    {"unit_at", 2, false, api_unit_at},
    {"move", 1, true, api_move},
    {"gather", 1, true, api_gather},
    {"drop", 1, true, api_drop},
    {"attack", 1, true, api_attack},
    {"recall", 1, false, api_recall},
    {"remember", 2, true, api_remember},
};

static const VmConst consts[] = {
    {"NORTH", DIR_NORTH}, {"EAST", DIR_EAST}, {"SOUTH", DIR_SOUTH}, {"WEST", DIR_WEST},
    {"UNKNOWN", TILE_UNKNOWN}, {"FLOOR", TILE_FLOOR}, {"WALL", TILE_WALL},
    {"CRUMBS", TILE_CRUMBS}, {"NEST", TILE_NEST},
    {"NOBODY", WHO_NOBODY}, {"ALLY", WHO_ALLY}, {"ENEMY", WHO_ENEMY},
    {"MEMORY_SLOTS", ARENA_MEMORY},
};

#define API_COUNT ((int)(sizeof api / sizeof api[0]))
#define CONST_COUNT ((int)(sizeof consts / sizeof consts[0]))


const KnownWord *bot_words(int *count)
{
    static const KnownWord words[] = {
        {"my_id", "my_id()", HL_API}, {"my_x", "my_x()", HL_API}, {"my_y", "my_y()", HL_API},
        {"my_hp", "my_hp()", HL_API}, {"my_cargo", "my_cargo()", HL_API},
        {"cargo_max", "cargo_max()", HL_API}, {"turn", "turn()", HL_API},
        {"map_width", "map_width()", HL_API}, {"map_height", "map_height()", HL_API},
        {"nest_x", "nest_x()", HL_API}, {"nest_y", "nest_y()", HL_API}, {"stored", "stored()", HL_API},
        {"goal", "goal()", HL_API}, {"look", "look(x, y)", HL_API}, {"crumbs", "crumbs(x, y)", HL_API},
        {"unit_at", "unit_at(x, y)", HL_API}, {"move", "move(dir)", HL_MOVE},
        {"gather", "gather(dir)", HL_CARGO}, {"drop", "drop(dir)", HL_CARGO},
        {"attack", "attack(dir)", HL_FIGHT}, {"recall", "recall(i)", HL_API},
        {"remember", "remember(i, value)", HL_API}, {"NORTH", NULL, HL_API}, {"EAST", NULL, HL_API},
        {"SOUTH", NULL, HL_API}, {"WEST", NULL, HL_API}, {"UNKNOWN", NULL, HL_API}, {"FLOOR", NULL, HL_API},
        {"WALL", NULL, HL_API}, {"CRUMBS", NULL, HL_API}, {"NEST", NULL, HL_API}, {"NOBODY", NULL, HL_API},
        {"ALLY", NULL, HL_API}, {"ENEMY", NULL, HL_API}, {"MEMORY_SLOTS", NULL, HL_API},
        {"on_enemy_detected", NULL, HL_API}, {"on_resource_depleted", NULL, HL_API},
        {"on_unit_damaged", NULL, HL_API}, {"on_route_blocked", NULL, HL_API},
        {"on_inventory_full", NULL, HL_API}, {"on_turn_started", NULL, HL_API},
        {"on_turn_ended", NULL, HL_API},
    };
    *count = (int)(sizeof words / sizeof words[0]);
    return words;
}

/* True if the list above names everything the game offers, in order. */
bool bot_words_complete(void)
{
    int count;
    const KnownWord *w = bot_words(&count);
    if (count != API_COUNT + CONST_COUNT + CB_COUNT) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        const char *name = i < API_COUNT               ? api[i].name
                         : i < API_COUNT + CONST_COUNT ? consts[i - API_COUNT].name
                                                       : bot_callback_name((Callback)(i - API_COUNT - CONST_COUNT));
        if (strcmp(w[i].name, name) != 0) {
            return false;
        }
    }
    return true;
}

/* The host lives as long as the program: ctx points to the rat being run. */
static BotCtx current;
static const VmHost host = {api, API_COUNT, consts, CONST_COUNT, &current};

/* --- building ------------------------------------------------------------------ */

void bot_init(BotProgram *p)
{
    memset(p, 0, sizeof *p);
    wt_init(&p->build);
}

void bot_free(BotProgram *p)
{
    wt_free(&p->build);
    memset(p, 0, sizeof *p);
}

static bool copy_tree(Worktree *dst, const Worktree *src_tree)
{
    size_t need = wt_serialize(src_tree, NULL, 0);
    static char data[WT_TOTAL_MAX + WT_MAX_NODES * (WT_PATH_BYTES + 32) + 64];
    if (need >= sizeof data) {
        return false;
    }
    wt_serialize(src_tree, data, sizeof data);
    return wt_deserialize(dst, data, need);
}

bool bot_is_source(const char *path)
{
    size_t len = strlen(path);
    return len > 2 && path[len - 2] == '.' && (path[len - 1] == 'c' || path[len - 1] == 'h') &&
           strncmp(path, "tests/", 6) != 0;
}

static bool is_source(const WtNode *n)
{
    return !n->is_dir && bot_is_source(n->path);
}

static uint64_t hash_text(uint64_t h, const char *s)
{
    do {
        h = (h ^ (unsigned char)*s) * 1099511628211ull;
    } while (*s++ != 0); /* with the NUL, so a name and a text do not run together */
    return h;
}

uint64_t bot_revision_add(uint64_t revision, const char *path, const char *text)
{
    return hash_text(hash_text(revision ^ 14695981039346656037ull, path), text);
}

const char *bot_source(const BotProgram *p, const char *path, int *index)
{
    int count = 0;
    for (int i = 0; i < p->build.count; i++) {
        const WtNode *n = &p->build.nodes[i];
        if (is_source(n)) {
            if (strcmp(n->path, path) == 0) {
                *index = count;
                return n->text;
            }
            count++;
        }
    }
    return NULL;
}

const char *bot_source_at(const BotProgram *p, int index, const char **path)
{
    for (int i = 0; i < p->build.count; i++) {
        const WtNode *n = &p->build.nodes[i];
        if (is_source(n) && index-- == 0) {
            *path = n->path;
            return n->text;
        }
    }
    return NULL;
}

/* A build that fails before the compiler has a line to point at. */
static bool refuse(BotProgram *p, const char *why)
{
    p->ok = false;
    p->program = 0;
    memset(&p->result, 0, sizeof p->result);
    snprintf(p->result.diag.msg, sizeof p->result.diag.msg, "%s", vm_text(why));
    return false;
}

static bool compile_build(BotProgram *p)
{
    VmFile files[VM_MAX_FILES];
    int count = 0;
    p->revision = 0;
    for (int i = 0; i < p->build.count; i++) {
        const WtNode *n = &p->build.nodes[i];
        if (!is_source(n)) {
            continue;
        }
        if (count == VM_MAX_FILES) {
            return refuse(p, "arquivos de código demais no projeto: a RatVM compila até 32");
        }
        p->revision = bot_revision_add(p->revision, n->path, n->text);
        files[count].name = n->path;
        files[count].text = n->text;
        count++;
    }
    p->file_count = count;
    p->program = vm_compile(files, count, &host, &p->result);
    p->ok = p->program != 0;
    if (p->ok && !vm_has_function(p->program, "on_turn_started")) {
        p->ok = false;
        p->program = 0;
        p->result.ok = false;
        memset(&p->result.diag, 0, sizeof p->result.diag);
        snprintf(p->result.diag.msg, sizeof p->result.diag.msg, "%s",
                 vm_text("falta 'void on_turn_started(void)': é a função que o jogo chama para cada rato a cada turno"));
    }
    for (int cb = 0; cb < CB_COUNT; cb++) {
        p->has[cb] = p->ok && vm_has_function(p->program, callback_names[cb]);
    }
    return p->ok;
}

bool bot_build(BotProgram *p, const Worktree *wt)
{
    if (!copy_tree(&p->build, wt)) {
        return refuse(p, "o projeto é grande demais para compilar");
    }
    return compile_build(p);
}

/* Only one RatVM program lives at a time; if something else ran in
 * between (a RatStudio mission), build the same sources again. */
static bool ensure_program(BotProgram *p)
{
    if (!p->ok) {
        return false;
    }
    if (vm_has_function(p->program, "on_turn_started")) {
        return true;
    }
    return compile_build(p);
}

/* --- running ------------------------------------------------------------------- */

static VmResult run;

static void append(char *dst, size_t size, const char *text)
{
    size_t used = strlen(dst);
    size_t n = strlen(text);
    if (used + n >= size) {
        n = size - used - 1;  /* keep what fits; the log is for reading */
    }
    memcpy(dst + used, text, n);
    dst[used + n] = 0;
}

static bool call(BotProgram *p, BotReport *rep, Callback cb, const int32_t *args, int argc)
{
    if (!p->has[cb] || rep->failed || rep->calls >= BOT_MAX_CALLS + 2) {
        return false;
    }
    int budget = BOT_STEP_BUDGET - rep->steps;
    if (budget <= 0) {
        return false;
    }
    vm_record_lines(&rep->lines);
    vm_call(p->program, callback_names[cb], args, argc, budget, &run);
    vm_record_lines(NULL);
    rep->ran = true;
    rep->calls++;
    rep->steps += run.steps;
    note_trail(rep, &run);
    if (rep->called[0] != 0) {
        append(rep->called, sizeof rep->called, " ");
    }
    append(rep->called, sizeof rep->called, callback_names[cb]);
    append(rep->output, sizeof rep->output, run.output);
    if (!run.ok) {
        rep->failed = true;
        rep->error = run.diag;
    }
    return run.ok;
}

/* The events of the last turn that concern this rat, in order. */
static void deliver_events(BotProgram *p, const Arena *a, int index, const ArenaLog *last, BotReport *rep)
{
    const Unit *u = &a->units[index];
    int delivered = 0;
    for (int e = 0; e < last->count && delivered < BOT_MAX_CALLS && !rep->failed; e++) {
        const ArenaEvent *ev = &last->events[e];
        int32_t args[2] = {ev->x, ev->y};
        switch (ev->kind) {
        case EV_ENEMY_SEEN:
            delivered += call(p, rep, CB_ENEMY_DETECTED, args, 2);
            break;
        case EV_DEPLETED:
            delivered += call(p, rep, CB_RESOURCE_DEPLETED, args, 2);
            break;
        case EV_BITE:
            if (ev->other == u->id) {
                args[0] = ev->value;
                delivered += call(p, rep, CB_UNIT_DAMAGED, args, 1);
            }
            break;
        case EV_BLOCKED:
        case EV_COLLISION:
        case EV_SWAP:
            if (ev->unit == u->id) {
                args[0] = p->last[index].dir;
                delivered += call(p, rep, CB_ROUTE_BLOCKED, args, 1);
            }
            break;
        case EV_INVALID:
            if (ev->unit == u->id && (ev->value == REFUSE_WALL || ev->value == REFUSE_INTO_THING)) {
                args[0] = p->last[index].dir;
                delivered += call(p, rep, CB_ROUTE_BLOCKED, args, 1);
            }
            break;
        case EV_INVENTORY_FULL:
            if (ev->unit == u->id) {
                delivered += call(p, rep, CB_INVENTORY_FULL, NULL, 0);
            }
            break;
        default:
            break;
        }
    }
}

void bot_plan(BotProgram *p, Arena *a, const ArenaLog *last, Intent intents[ARENA_MAX_UNITS],
              BotReport reports[ARENA_MAX_UNITS])
{
    bool ready = ensure_program(p);
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->side != SIDE_COLONY) {
            continue;
        }
        BotReport *rep = &reports[i];
        memset(rep, 0, sizeof *rep);
        memset(&intents[i], 0, sizeof intents[i]);
        rep->unit_id = u->id;
        if (!u->alive || !ready) {
            continue;
        }
        current.arena = a;
        current.index = i;
        current.intent = &intents[i];
        current.report = rep;
        current.may_act = true;
        if (last != NULL) {
            deliver_events(p, a, i, last, rep);
        }
        call(p, rep, CB_TURN_STARTED, NULL, 0);
        if (rep->failed) {
            memset(&intents[i], 0, sizeof intents[i]); /* a crashed program does nothing */
            intents[i].line = rep->error.line;
        }
        rep->intent = intents[i];
        p->last[i] = intents[i];
    }
    current.arena = NULL;
}

void bot_turn_ended(BotProgram *p, Arena *a, BotReport reports[ARENA_MAX_UNITS])
{
    if (!ensure_program(p) || !p->has[CB_TURN_ENDED]) {
        return;
    }
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->side != SIDE_COLONY || !u->alive) {
            continue;
        }
        Intent ignored;
        memset(&ignored, 0, sizeof ignored);
        current.arena = a;
        current.index = i;
        current.intent = &ignored;
        current.report = &reports[i];
        current.may_act = false;
        call(p, &reports[i], CB_TURN_ENDED, NULL, 0);
    }
    current.arena = NULL;
}

void bot_report_errors(const Arena *a, const BotReport reports[ARENA_MAX_UNITS], ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == SIDE_COLONY && reports[i].failed && log->count < ARENA_MAX_EVENTS) {
            ArenaEvent *e = &log->events[log->count++];
            memset(e, 0, sizeof *e);
            e->kind = EV_SCRIPT_ERROR;
            e->unit = reports[i].unit_id;
            e->other = -1;
            e->line = reports[i].error.line;
        }
    }
}

void bot_play_turn(BotProgram *p, Arena *a, ArenaLog *log, BotReport reports[ARENA_MAX_UNITS])
{
    Intent intents[ARENA_MAX_UNITS];
    memset(intents, 0, sizeof intents);
    bot_plan(p, a, log, intents, reports);
    arena_bug_intents(a, intents);
    arena_resolve(a, intents, log);
    bot_report_errors(a, reports, log);
    bot_turn_ended(p, a, reports);
}
