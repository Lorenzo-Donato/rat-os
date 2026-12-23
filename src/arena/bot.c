#include "arena/bot.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot_api.h"
#include "arena/bot_parts.h"
#include "arena/rules.h"
#include "vm/messages.h"

const char *const bot_callback_names[CB_COUNT] = {
    "on_enemy_detected", "on_resource_depleted", "on_unit_damaged", "on_route_blocked",
    "on_inventory_full", "on_turn_started", "on_turn_ended", "on_colony_turn", "on_round_started", "on_craft",
    "on_task", "on_rat_lost", "on_work_lost", "on_nest_hit", "on_hungry", "on_enemy_spell",
    "on_item", "on_item_found", "on_trap_found", "on_species", "on_component", "on_spells", "on_monument", "on_walls", "on_barracks", "on_workshop", "on_inns", "on_library", "on_school",
    "on_tunnels", "on_atlas",
};

const char *bot_callback_name(Callback cb)
{
    return cb >= 0 && cb < CB_COUNT ? bot_callback_names[cb] : "";
}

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

static uint64_t bot_hash_text(uint64_t h, const char *s)
{
    do {
        h = (h ^ (unsigned char)*s) * 1099511628211ull;
    } while (*s++ != 0); /* with the NUL, so a name and a text do not run together */
    return h;
}

uint64_t bot_revision_add(uint64_t revision, const char *path, const char *text)
{
    return bot_hash_text(bot_hash_text(revision ^ 14695981039346656037ull, path), text);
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

const char *bot_function_at(const BotProgram *p, int file, int line)
{
    const VmFunction *in = NULL;
    for (int i = 0; i < p->func_count; i++) {
        const VmFunction *fn = &p->funcs[i];
        if (fn->file_index == file && fn->line <= line && (in == NULL || fn->line > in->line)) {
            in = fn;
        }
    }
    return in != NULL ? in->name : "";
}

void bot_line_at(const BotProgram *p, int file, int line, char *out, size_t size)
{
    const char *path;
    const char *text = bot_source_at(p, file, &path);
    for (; text != NULL && line > 1 && *text != 0; line--) {
        text += strcspn(text, "\n");
        text += *text == '\n';
    }
    if (text == NULL || line < 1) {
        out[0] = 0;
        return;
    }
    text += strspn(text, " \t");
    snprintf(out, size, "%.*s", (int)strcspn(text, "\r\n"), text);
}

void bot_acted_at(const BotProgram *p, const BotReport *r, char *out, size_t size)
{
    const char *path = "?";
    bot_source_at(p, r->acted_in, &path);
    snprintf(out, size, "%s:%d", path, r->intent.line);
}

/* A build that fails before the compiler has a line to point at. */
static bool bot_refuse(BotProgram *p, const char *why)
{
    p->ok = false;
    p->program = 0;
    memset(&p->result, 0, sizeof p->result);
    snprintf(p->result.diag.msg, sizeof p->result.diag.msg, "%s", vm_text(why));
    return false;
}

unsigned bot_locks(const Arena *a, Side side)
{
    unsigned locked = 0;
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
        locked |= module_owned(a, side, (Module)m) ? 0 : MODULE_BIT(m);
    }
    return locked;
}

/* "Unknown name" is true and helps nobody when the name is a word that
 * some module brings. */
static void explain_locked(BotProgram *p)
{
    int index;
    const char *text = bot_source(p, p->result.diag.file, &index);
    for (int line = 1; text != NULL && line < p->result.diag.line; line++) {
        text = strchr(text, '\n');
        text += text != NULL;
    }
    char word[32];
    const Module m = text != NULL ? bot_locked_word(text, p->locked, word, sizeof word) : MOD_NONE;
    if (m != MOD_NONE) {
        snprintf(p->result.diag.msg, sizeof p->result.diag.msg, vm_text("%s vem com o módulo %s, que a colônia ainda não pegou nesta run"),
                 word, module_name(m));
    }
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
            return bot_refuse(p, "arquivos de código demais no projeto: a RatVM compila até 32");
        }
        p->revision = bot_revision_add(p->revision, n->path, n->text);
        files[count].name = n->path;
        files[count].text = n->text;
        count++;
    }
    p->file_count = count;
    p->program = vm_compile(files, count, bot_host_without(p->locked), &p->result);
    p->ok = p->program != 0;
    if (!p->ok && p->locked != 0) {
        explain_locked(p);
    }
    if (p->ok && !vm_has_function(p->program, "on_turn_started")) {
        p->ok = false;
        p->program = 0;
        p->result.ok = false;
        memset(&p->result.diag, 0, sizeof p->result.diag);
        snprintf(p->result.diag.msg, sizeof p->result.diag.msg, "%s",
                 vm_text("falta 'void on_turn_started(void)': é a função que o jogo chama para cada rato a cada turno"));
    }
    p->func_count = 0;
    while (p->ok && p->func_count < VM_MAX_FUNCS && vm_function_at(p->program, p->func_count, &p->funcs[p->func_count])) {
        p->func_count++;
    }
    for (int cb = 0; cb < CB_COUNT; cb++) {
        p->has[cb] = p->ok && vm_has_function(p->program, bot_callback_names[cb]);
    }
    return p->ok;
}

bool bot_build(BotProgram *p, const Worktree *wt)
{
    if (!copy_tree(&p->build, wt)) {
        return bot_refuse(p, "o projeto é grande demais para compilar");
    }
    p->coached = 0;
    return compile_build(p);
}

/* Alternate between the two immutable builds. Locked module tables
 * are rebuilt in shared storage, so never reactivate a filtered host. */
bool bot_ensure_program(BotProgram *p)
{
    if (!p->ok) {
        return false;
    }
    if (vm_has_function(p->program, "on_turn_started")) {
        return true;
    }
    if (!p->locked && vm_activate(p->program, bot_host_without(0))) {
        return true;
    }
    return compile_build(p);
}

/* --- running ------------------------------------------------------------------- */

/* Adds the steps of a call to the rat's turn, while they fit. */
void bot_note_trail(BotReport *rep, const VmResult *run)
{
    for (int i = 0; i < run->trace_count && rep->trail_count < BOT_TRAIL; i++) {
        BotStep *s = &rep->trail[rep->trail_count++];
        s->file = (int16_t)run->trace[i].file;
        s->line = (int16_t)run->trace[i].line;
        bot_note_variables(&run->trace[i], s->vars, sizeof s->vars);
    }
}

int bot_budget(const Arena *a, Side side)
{
    const Colony *c = &a->colony[side];
    int steps = arena_steps(a, side);
    steps /= a->now == ROUND_BLACKOUT ? BLACKOUT_SHARE : 1;
    return steps - steps * c->debt / 100;
}

void bot_append(char *dst, size_t size, const char *text)
{
    size_t used = strlen(dst);
    size_t n = strlen(text);
    if (used + n >= size) {
        n = size - used - 1;  /* keep what fits; the log is for reading */
    }
    memcpy(dst + used, text, n);
    dst[used + n] = 0;
}

VmResult bot_run;

bool bot_call(BotProgram *p, BotReport *rep, Callback cb, const int32_t *args, int argc)
{
    if (!p->has[cb]) {
        rep->missed |= 1u << cb;
        return false;
    }
    if (rep->failed || rep->calls >= BOT_MAX_CALLS + 4 + MOD_COUNT) {
        return false;
    }
    int budget = bot_budget(bot_current.arena, bot_current.side) - rep->steps;
    if (budget <= 0) {
        return false;
    }
    vm_record_lines(&rep->lines);
    vm_call(p->program, bot_callback_names[cb], args, argc, budget, &bot_run);
    vm_record_lines(NULL);
    rep->ran = true;
    rep->calls++;
    rep->heard |= 1u << cb;
    rep->steps += bot_run.steps;
    rep->leaked += bot_run.ok ? bot_run.leaked_blocks : 0;
    bot_note_trail(rep, &bot_run);
    if (rep->called[0] != 0) {
        bot_append(rep->called, sizeof rep->called, " ");
    }
    bot_append(rep->called, sizeof rep->called, bot_callback_names[cb]);
    bot_append(rep->output, sizeof rep->output, bot_run.output);
    if (!bot_run.ok) {
        rep->failed = true;
        rep->error = bot_run.diag;
    }
    return bot_run.ok;
}

void bot_note_thrift(const Arena *a, Side side, const BotReport reports[ARENA_MAX_UNITS], const BotReport *mind, TurnInput *in)
{
    int steps = mind->steps;
    int rats = 0;
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == side && a->units[i].alive) {
            steps += reports[i].steps;
            rats += reports[i].ran;
        }
    }
    in->orders[side].thrift = rats == 0 || steps >= BOT_THRIFTY * rats ? 0 : steps < BOT_VERY_THRIFTY * rats ? THRIFT_MUCH : THRIFT_SOME;
}

void bot_turn_ended(BotProgram *p, Arena *a, Side side, int pilot, BotReport reports[ARENA_MAX_UNITS])
{
    if (!p->has[CB_TURN_ENDED] || !bot_ensure_program(p)) {
        return;
    }
    ColonyOrder none;
    memset(&none, 0, sizeof none);
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!bot_runs(u, side, pilot) || !u->alive) {
            continue;
        }
        Intent ignored;
        memset(&ignored, 0, sizeof ignored);
        bot_current = (BotCtx){a, i, side, &ignored, &none, &p->ordered_in, &reports[i], false, {0}, p};
        bot_call(p, &reports[i], CB_TURN_ENDED, NULL, 0);
    }
    bot_current.arena = NULL;
}

void bot_report_errors(const Arena *a, const BotReport reports[ARENA_MAX_UNITS], ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side != SIDE_BUGS && reports[i].failed && log->count < ARENA_MAX_EVENTS) {
            log->events[log->count++] = (ArenaEvent){.kind = EV_SCRIPT_ERROR, .unit = reports[i].unit_id, .other = -1,
                                                     .line = reports[i].error.line, .side = a->units[i].side};
        }
    }
}

void bot_play_turn(BotProgram *p, Arena *a, ArenaLog *log, BotReport reports[ARENA_MAX_UNITS])
{
    static BotReport mind;
    TurnInput in;
    memset(&in, 0, sizeof in);
    bot_plan(p, a, SIDE_COLONY, EVERY_PILOT, log, &in, reports, &mind);
    arena_bug_intents(a, in.intents);
    arena_resolve_turn(a, &in, log);
    bot_report_errors(a, reports, log);
    bot_turn_ended(p, a, SIDE_COLONY, EVERY_PILOT, reports);
}
