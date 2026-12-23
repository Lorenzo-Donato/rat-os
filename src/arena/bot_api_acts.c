/* A rat's action, its memory between turns and the task of a run. */
#include <stdio.h>
#include <string.h>

#include "arena/bot_api.h"
#include "arena/bot_api_parts.h"
#include "arena/run.h"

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
void bot_note_variables(const VmSnapshot *m, char *out, size_t size)
{
    out[0] = 0;
    for (int i = m->object_count - 1; i >= 0; i--) {
        const VmObject *o = &m->objects[i];
        bool plain = !o->heap && !o->pointers && !o->record && o->cells == 1 && o->shown == 1;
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

static int32_t act_on(void *ctx, ActionKind kind, int dir, int what)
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
    c->intent->what = what;
    c->intent->line = vm_host_line();
    c->report->acted_in = vm_host_file();
    VmSnapshot now;
    vm_host_memory(&now);
    bot_note_variables(&now, c->report->seen, sizeof c->report->seen);
    return 0;
}

static int32_t act(void *ctx, ActionKind kind, int dir)
{
    return act_on(ctx, kind, dir, 0);
}

int32_t api_build(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_BUILD, args[0], args[1]);
}

int32_t api_reinforce(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_REINFORCE, args[0]);
}

int32_t api_repair(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_REPAIR, args[0]);
}

int32_t api_dig(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DIG, args[0]);
}

int32_t api_salvage(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_SALVAGE, args[0]);
}

int32_t api_equip(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_EQUIP, args[0], args[1]);
}

int32_t api_hand(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_HAND, args[0]);
}

int32_t api_disarm(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DISARM, args[0]);
}

int32_t api_set_trap(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_SET_TRAP, args[0], args[1]);
}

int32_t api_move(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_MOVE, args[0]);
}

int32_t api_gather(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_GATHER, args[0]);
}

int32_t api_drop(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DROP, args[0]);
}

int32_t api_attack(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_ATTACK, args[0]);
}

/* A worker learns another trade from what is beside it. */
int32_t api_train(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_TRAIN, args[0], args[1]);
}

int32_t api_train_price(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    return arena_train_price((Kind)args[0]);
}

/* --- memory between turns -------------------------------------------------------- */

static void check_slot(const BotCtx *c, int32_t slot, const char *fn)
{
    const int has = arena_memory(caller(c));
    if (slot < 0 || slot >= has) {
        vm_host_fail("%s(%d): a memória do rato tem %d posições, de 0 a %d", fn, slot, has, has - 1);
    }
}

int32_t api_memory_slots(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_memory(caller(ctx));
}

int32_t api_recall(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(ctx, args[0], "recall");
    const int32_t value = caller(ctx)->memory[args[0]];
    observe_memory(ctx, false, args[0], false, value, value);
    return value;
}

int32_t api_remember(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(ctx, args[0], "remember");
    BotCtx *c = ctx;
    if (c->index < 0) {
        return 0; /* the colony as a whole writes on the board: share */
    }
    observe_memory(c, false, args[0], true, caller(ctx)->memory[args[0]], args[1]);
    c->arena->units[c->index].memory[args[0]] = args[1];
    return 0;
}

/* --- the task of a run ------------------------------------------------------------ */

static const Task *task_of(const BotCtx *c)
{
    return &c->arena->task;
}

static void check_mark(const BotCtx *c, int32_t i, const char *fn)
{
    if (i < 0 || i >= task_of(c)->marks) {
        vm_host_fail("%s(%d): marks() diz quantas marcas há, e a primeira é a 0", fn, i);
    }
}

int32_t api_marks(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return task_of(ctx)->marks;
}

static int32_t mark_place(const BotCtx *c, int32_t i, const char *fn, bool row)
{
    int x;
    int y;
    check_mark(c, i, fn);
    task_mark(c->arena, c->side, i, &x, &y);
    return row ? y : x;
}

int32_t api_mark_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return mark_place(ctx, args[0], "mark_x", false);
}

int32_t api_mark_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return mark_place(ctx, args[0], "mark_y", true);
}

int32_t api_mark_value(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_mark(ctx, args[0], "mark_value");
    return task_of(ctx)->value[args[0]];
}

int32_t api_mark_done(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_mark(ctx, args[0], "mark_done");
    return our_colony(ctx)->run.lit[args[0]];
}

/* One of ours stands on it. */
int32_t api_mark_taken(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const int o = arena_unit_at(c->arena, mark_place(c, args[0], "mark_taken", false), mark_place(c, args[0], "mark_taken", true));
    return o >= 0 && c->arena->units[o].side == c->side;
}

int32_t api_task_open(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return task_of(c)->kind != TASK_NONE && our_colony(c)->run.solved == 0;
}

/* Runs only: elsewhere a way is something to research. */
int32_t api_toward(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Unit *u = caller(c);
    return c->arena->run ? arena_toward(c->arena, c->side, u->x, u->y, args[0], args[1]) : -1;
}

int32_t api_press(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return act(ctx, ACT_PRESS, 0);
}

int32_t api_stay(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return act(ctx, ACT_STAY, 0);
}
