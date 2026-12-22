#include "arena/bot.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot_api.h"
#include "arena/rules.h"
#include "vm/messages.h"

static const char *const callback_names[CB_COUNT] = {
    "on_enemy_detected", "on_resource_depleted", "on_unit_damaged", "on_route_blocked",
    "on_inventory_full", "on_turn_started", "on_turn_ended", "on_colony_turn", "on_round_started", "on_craft",
    "on_task", "on_rat_lost", "on_work_lost", "on_nest_hit", "on_hungry", "on_enemy_spell",
    "on_item", "on_item_found", "on_trap_found", "on_species", "on_component", "on_spells", "on_monument", "on_walls", "on_barracks", "on_workshop", "on_inns", "on_library", "on_school",
    "on_tunnels", "on_atlas",
};

const char *bot_callback_name(Callback cb)
{
    return cb >= 0 && cb < CB_COUNT ? callback_names[cb] : "";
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
static bool refuse(BotProgram *p, const char *why)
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
            return refuse(p, "arquivos de código demais no projeto: a RatVM compila até 32");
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
        p->has[cb] = p->ok && vm_has_function(p->program, callback_names[cb]);
    }
    return p->ok;
}

bool bot_build(BotProgram *p, const Worktree *wt)
{
    if (!copy_tree(&p->build, wt)) {
        return refuse(p, "o projeto é grande demais para compilar");
    }
    p->coached = 0;
    return compile_build(p);
}

/* Alternate between the two immutable builds. Locked module tables
 * are rebuilt in shared storage, so never reactivate a filtered host. */
static bool ensure_program(BotProgram *p)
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
static void note_trail(BotReport *rep, const VmResult *run)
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

static VmResult run;

static bool call(BotProgram *p, BotReport *rep, Callback cb, const int32_t *args, int argc)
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
    vm_call(p->program, callback_names[cb], args, argc, budget, &run);
    vm_record_lines(NULL);
    rep->ran = true;
    rep->calls++;
    rep->heard |= 1u << cb;
    rep->steps += run.steps;
    rep->leaked += run.ok ? run.leaked_blocks : 0;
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
    const Colony *home = &a->colony[u->side];
    for (int e = 0; e < last->count && delivered < BOT_MAX_CALLS && !rep->failed; e++) {
        const ArenaEvent *ev = &last->events[e];
        int32_t args[2] = {ev->x, ev->y};
        switch (ev->kind) {
        case EV_ENEMY_SEEN:
            delivered += ev->side == u->side && call(p, rep, CB_ENEMY_DETECTED, args, 2);
            break;
        case EV_DEPLETED:
            delivered += home->visible[ev->y][ev->x] && call(p, rep, CB_RESOURCE_DEPLETED, args, 2);
            break;
        case EV_BITE:
        case EV_SHOT:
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

/* The fiction of a fault: which harm a real mistake in C does here. */
static FaultEffect effect_of(const VmDiag *d)
{
    if (d->kind != VM_ERR_MEMORY) {
        return FAULT_STUN; /* an endless loop, a division by zero */
    }
    switch (d->fault) {
    case FAULT_OUT_OF_BOUNDS:
    case FAULT_WILD: return FAULT_CORRUPT;
    case FAULT_FREED:
    case FAULT_DOUBLE_FREE:
    case FAULT_BAD_FREE:
    case FAULT_DEAD_FRAME: return FAULT_DAMAGE;
    default: return FAULT_STUN;
    }
}

static void note_faults(const BotReport *rep, uint8_t *fault, uint8_t *leaks)
{
    *fault = rep->failed ? (uint8_t)(effect_of(&rep->error) + 1) : 0;
    *leaks = (uint8_t)(rep->leaked < 10 ? rep->leaked : 10);
}

/* The same pieces, from the lightest to the heaviest? */
static bool in_order(const int32_t *before, const int32_t *after, int n)
{
    int balance[CRAFT_PIECES_MAX * 4] = {0};
    for (int i = 0; i < n; i++) {
        if ((i > 0 && after[i - 1] > after[i]) || after[i] < 0 || after[i] >= CRAFT_PIECES_MAX * 4) {
            return false;
        }
        balance[before[i]]++;
        balance[after[i]]--;
    }
    for (int i = 0; i < CRAFT_PIECES_MAX * 4; i++) {
        if (balance[i] != 0) {
            return false;
        }
    }
    return true;
}

/* A job just began: its pieces go to the program, with a turn's steps of
 * their own. Whatever goes wrong there only costs the fine finish. */
static void sort_pieces(BotProgram *p, const Arena *a, Side side, ColonyOrder *o, BotReport *mind)
{
    const Job *j = &a->colony[side].job;
    if (j->item == ITEM_NONE || !j->fresh || !p->has[CB_CRAFT] || !vm_takes_array(p->program, callback_names[CB_CRAFT])) {
        return;
    }
    int32_t before[CRAFT_PIECES_MAX];
    int32_t after[CRAFT_PIECES_MAX];
    const int n = craft_pieces(j, before);
    memcpy(after, before, sizeof after[0] * (size_t)n);
    vm_record_lines(&mind->lines);
    vm_call_with_array(p->program, callback_names[CB_CRAFT], after, n, bot_budget(a, side), &run);
    vm_record_lines(NULL);
    note_trail(mind, &run);
    append(mind->output, sizeof mind->output, run.output);
    mind->craft_steps = run.steps;
    mind->craft_failed = !run.ok;
    if (!run.ok) {
        mind->error = run.diag;
    }
    o->sort_steps = run.steps;
    o->sorted = run.ok && in_order(before, after, n);
}

/* What befell the colony in the last turn, in order. */
static void deliver_news(BotProgram *p, const Arena *a, Side side, const ArenaLog *last, BotReport *mind)
{
    bool struck = false;
    int told = 0;
    for (int e = 0; e < last->count && told < BOT_MAX_CALLS && !mind->failed; e++) {
        const ArenaEvent *ev = &last->events[e];
        int32_t args[3] = {ev->x, ev->y, 0};
        if (ev->kind == EV_DIED && ev->side == side) {
            told += call(p, mind, CB_RAT_LOST, args, 2);
        } else if (ev->kind == EV_RUINED && ev->side == side && ev->other != KIND_NONE) {
            told += call(p, mind, CB_WORK_LOST, (int32_t[]){ev->other, ev->x, ev->y}, 3);
        } else if (ev->kind == EV_HUNGRY && ev->side == side) {
            args[0] = ev->value;
            told += call(p, mind, CB_HUNGRY, args, 1);
        } else if (ev->kind == EV_CAST && ev->side != side) {
            args[0] = ev->value;
            told += call(p, mind, CB_ENEMY_SPELL, args, 1);
        } else if (ev->kind == EV_FIND && ev->side == side) {
            told += call(p, mind, CB_ITEM_FOUND, (int32_t[]){ev->x, ev->y, ev->other}, 3);
        } else if (ev->kind == EV_SPECIES && ev->side == side) {
            told += call(p, mind, CB_SPECIES, (int32_t[]){ev->x, ev->y, ev->other}, 3);
        } else if (ev->kind == EV_COMPONENT && ev->side == side) {
            told += call(p, mind, CB_COMPONENT, (int32_t[]){ev->other, ev->value}, 2);
        } else if (ev->kind == EV_TRAP_SEEN && ev->side == side) {
            told += call(p, mind, CB_TRAP_FOUND, (int32_t[]){ev->x, ev->y, ev->other}, 3);
        } else if (ev->kind == EV_STRUCK && !struck && arena_nest_at(a, ev->x, ev->y) == (int)side) {
            struck = true; /* however many hit it */
            args[0] = a->colony[side].nest_hp;
            told += call(p, mind, CB_NEST_HIT, args, 1);
        }
    }
}

/* Once per turn for the whole colony: orders, no actions. */
static void plan_colony(BotProgram *p, Arena *a, const ArenaLog *last, TurnInput *in, BotReport *mind)
{
    Intent none;
    memset(&none, 0, sizeof none);
    memset(mind, 0, sizeof *mind);
    bot_current.index = -1;
    bot_current.nearest.valid = false;
    bot_current.intent = &none;
    bot_current.report = mind;
    bot_current.may_act = false;
    if (arena_colony_rules(a)) {
        /* who runs the colony every other turn hears of both */
        const int late = a->round > 0 ? a->colony[bot_current.side].reaction : 0;
        const int since = a->round_every > 0 ? a->turn % a->round_every - late : -1;
        if (since == 0 || (since == 1 && p->earlier != NULL)) {
            int32_t now = (int32_t)a->now;
            call(p, mind, CB_ROUND_STARTED, &now, 1);
        }
        if (p->earlier != NULL) {
            deliver_news(p, a, bot_current.side, p->earlier, mind);
        }
        if (last != NULL) {
            deliver_news(p, a, bot_current.side, last, mind);
        }
        call(p, mind, CB_COLONY_TURN, NULL, 0);
    }
    if (mind->failed) {
        memset(&in->orders[bot_current.side], 0, sizeof in->orders[bot_current.side]);
    } else if (arena_colony_rules(a)) {
        sort_pieces(p, a, bot_current.side, &in->orders[bot_current.side], mind);
    }
    a->colony[bot_current.side].stats.steps += mind->steps + mind->craft_steps;
}

/* In a run: the task, and then each module the colony took, until one of
 * them asks for an action. */
static void call_modules(BotProgram *p, const Arena *a, Side side, const Intent *asked, BotReport *rep)
{
    if (a->run && asked->kind == ACT_NONE && a->task.kind != TASK_NONE && a->colony[side].run.solved == 0) {
        call(p, rep, CB_TASK, NULL, 0);
    }
    for (int m = MOD_NONE + 1; a->run && m < MOD_COUNT && asked->kind == ACT_NONE; m++) {
        if (module_owned(a, side, (Module)m)) {
            call(p, rep, bot_module_callback((Module)m), NULL, 0);
        }
    }
}

/* What the program says an item is worth to this rat; 0 for none at all. */
static int worth(BotProgram *p, Item item, int quality, BotReport *rep)
{
    const int32_t args[2] = {(int32_t)item, quality};
    return item != ITEM_NONE && call(p, rep, CB_ITEM, args, 2) ? run.exit_code : 0;
}

/* It stands on something: change what it wears for that? The higher note
 * stays, and with no function to ask, the game's own table answers. */
static bool takes(BotProgram *p, const Arena *a, int i, BotReport *rep)
{
    const Unit *u = &a->units[i];
    const int at = arena_find_at(a, u->x, u->y);
    if (at < 0) {
        return false;
    }
    const Find *f = &a->finds[at];
    if (!p->has[CB_ITEM]) {
        rep->missed |= 1u << CB_ITEM;
        return gear_wants(a, i);
    }
    const int found = worth(p, f->item, f->quality, rep);
    return found > 0 && found > worth(p, u->item, u->quality, rep) && !rep->failed;
}

static void plan_rat(BotProgram *p, const Arena *a, int i, const ArenaLog *last, TurnInput *in, BotReport *rep)
{
    Intent *intent = &in->intents[i];
    bot_current.index = i;
    bot_current.nearest.valid = false;
    bot_current.intent = intent;
    bot_current.report = rep;
    bot_current.may_act = true;
    if (last != NULL) {
        deliver_events(p, a, i, last, rep);
    }
    bot_current.may_act = false;
    in->takes[i] = takes(p, a, i, rep);
    bot_current.may_act = true;
    call_modules(p, a, a->units[i].side, intent, rep);
    if (!a->run || intent->kind == ACT_NONE) {
        call(p, rep, CB_TURN_STARTED, NULL, 0);
    }
    if (rep->failed) {
        memset(intent, 0, sizeof *intent); /* a crashed program does nothing */
        intent->line = rep->error.line;
    }
    note_faults(rep, &in->faults[i], &in->leaks[i]);
    in->steps[i] = (uint16_t)(rep->steps < UINT16_MAX ? rep->steps : UINT16_MAX);
    rep->intent = *intent;
    p->last[i] = *intent;
}

static bool runs(const Unit *u, Side side, int pilot)
{
    return u->side == side && (pilot == EVERY_PILOT || u->pilot == pilot);
}

void bot_plan(BotProgram *p, Arena *a, Side side, int pilot, const ArenaLog *last, TurnInput *in,
              BotReport reports[ARENA_MAX_UNITS], BotReport *mind)
{
    bool ready = ensure_program(p);
    bot_current.program = p;
    bot_current.arena = a;
    bot_current.side = side;
    bot_current.order = &in->orders[side];
    bot_current.ordered_in = &p->ordered_in;
    p->ordered_in = -1;
    if (ready && (pilot == EVERY_PILOT || a->turn % 2 == pilot)) {
        plan_colony(p, a, last, in, mind);
        mind->ally = pilot == 1;
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (!runs(u, side, pilot)) {
            continue;
        }
        memset(&reports[i], 0, sizeof reports[i]);
        memset(&in->intents[i], 0, sizeof in->intents[i]);
        reports[i].unit_id = u->id;
        reports[i].ally = pilot == 1;
        if (u->alive && ready) {
            plan_rat(p, a, i, last, in, &reports[i]);
        }
        a->colony[side].stats.steps += reports[i].steps;
    }
    bot_current.arena = NULL;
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
    if (!p->has[CB_TURN_ENDED] || !ensure_program(p)) {
        return;
    }
    ColonyOrder none;
    memset(&none, 0, sizeof none);
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!runs(u, side, pilot) || !u->alive) {
            continue;
        }
        Intent ignored;
        memset(&ignored, 0, sizeof ignored);
        bot_current = (BotCtx){a, i, side, &ignored, &none, &p->ordered_in, &reports[i], false, {0}, p};
        call(p, &reports[i], CB_TURN_ENDED, NULL, 0);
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
