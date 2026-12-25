/* A turn of a bot: the news it hears, and what each rat decides. */
#include <string.h>

#include "arena/bot.h"
#include "arena/bot_api.h"
#include "arena/bot_parts.h"
#include "arena/rules.h"
#include "core/text.h"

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
            delivered += ev->side == u->side && bot_call(p, rep, CB_ENEMY_DETECTED, args, 2);
            break;
        case EV_DEPLETED:
            delivered += home->visible[ev->y][ev->x] && bot_call(p, rep, CB_RESOURCE_DEPLETED, args, 2);
            break;
        case EV_BITE:
        case EV_SHOT:
            if (ev->other == u->id) {
                args[0] = ev->value;
                delivered += bot_call(p, rep, CB_UNIT_DAMAGED, args, 1);
            }
            break;
        case EV_BLOCKED:
        case EV_COLLISION:
        case EV_SWAP:
            if (ev->unit == u->id) {
                args[0] = p->last[index].dir;
                delivered += bot_call(p, rep, CB_ROUTE_BLOCKED, args, 1);
            }
            break;
        case EV_INVALID:
            if (ev->unit == u->id && (ev->value == REFUSE_WALL || ev->value == REFUSE_INTO_THING)) {
                args[0] = p->last[index].dir;
                delivered += bot_call(p, rep, CB_ROUTE_BLOCKED, args, 1);
            }
            break;
        case EV_INVENTORY_FULL:
            if (ev->unit == u->id) {
                delivered += bot_call(p, rep, CB_INVENTORY_FULL, NULL, 0);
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
    if (j->item == ITEM_NONE || !j->fresh || !p->has[CB_CRAFT] || !vm_takes_array(p->program, bot_callback_names[CB_CRAFT])) {
        return;
    }
    int32_t before[CRAFT_PIECES_MAX];
    int32_t after[CRAFT_PIECES_MAX];
    const int n = craft_pieces(j, before);
    memcpy(after, before, sizeof after[0] * (size_t)n);
    vm_record_lines(&mind->lines);
    vm_call_with_array(p->program, bot_callback_names[CB_CRAFT], after, n, bot_budget(a, side), &bot_run);
    vm_record_lines(NULL);
    bot_note_trail(mind, &bot_run);
    text_append(mind->output, sizeof mind->output, bot_run.output);
    mind->craft_steps = bot_run.steps;
    mind->craft_failed = !bot_run.ok;
    if (!bot_run.ok) {
        mind->error = bot_run.diag;
    }
    o->sort_steps = bot_run.steps;
    o->sorted = bot_run.ok && in_order(before, after, n);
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
            told += bot_call(p, mind, CB_RAT_LOST, args, 2);
        } else if (ev->kind == EV_RUINED && ev->side == side && ev->other != KIND_NONE) {
            told += bot_call(p, mind, CB_WORK_LOST, (int32_t[]){ev->other, ev->x, ev->y}, 3);
        } else if (ev->kind == EV_HUNGRY && ev->side == side) {
            args[0] = ev->value;
            told += bot_call(p, mind, CB_HUNGRY, args, 1);
        } else if (ev->kind == EV_CAST && ev->side != side) {
            args[0] = ev->value;
            told += bot_call(p, mind, CB_ENEMY_SPELL, args, 1);
        } else if (ev->kind == EV_FIND && ev->side == side) {
            told += bot_call(p, mind, CB_ITEM_FOUND, (int32_t[]){ev->x, ev->y, ev->other}, 3);
        } else if (ev->kind == EV_SPECIES && ev->side == side) {
            told += bot_call(p, mind, CB_SPECIES, (int32_t[]){ev->x, ev->y, ev->other}, 3);
        } else if (ev->kind == EV_COMPONENT && ev->side == side) {
            told += bot_call(p, mind, CB_COMPONENT, (int32_t[]){ev->other, ev->value}, 2);
        } else if (ev->kind == EV_TRAP_SEEN && ev->side == side) {
            told += bot_call(p, mind, CB_TRAP_FOUND, (int32_t[]){ev->x, ev->y, ev->other}, 3);
        } else if (ev->kind == EV_STRUCK && !struck && arena_nest_at(a, ev->x, ev->y) == (int)side) {
            struck = true; /* however many hit it */
            args[0] = a->colony[side].nest_hp;
            told += bot_call(p, mind, CB_NEST_HIT, args, 1);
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
            bot_call(p, mind, CB_ROUND_STARTED, &now, 1);
        }
        if (p->earlier != NULL) {
            deliver_news(p, a, bot_current.side, p->earlier, mind);
        }
        if (last != NULL) {
            deliver_news(p, a, bot_current.side, last, mind);
        }
        bot_call(p, mind, CB_COLONY_TURN, NULL, 0);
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
        bot_call(p, rep, CB_TASK, NULL, 0);
    }
    for (int m = MOD_NONE + 1; a->run && m < MOD_COUNT && asked->kind == ACT_NONE; m++) {
        if (module_owned(a, side, (Module)m)) {
            bot_call(p, rep, bot_module_callback((Module)m), NULL, 0);
        }
    }
}

/* What the program says an item is worth to this rat; 0 for none at all. */
static int worth(BotProgram *p, Item item, int quality, BotReport *rep)
{
    const int32_t args[2] = {(int32_t)item, quality};
    return item != ITEM_NONE && bot_call(p, rep, CB_ITEM, args, 2) ? bot_run.exit_code : 0;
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
        bot_call(p, rep, CB_TURN_STARTED, NULL, 0);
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

bool bot_runs(const Unit *u, Side side, int pilot)
{
    return u->side == side && (pilot == EVERY_PILOT || u->pilot == pilot);
}

void bot_plan(BotProgram *p, Arena *a, Side side, int pilot, const ArenaLog *last, TurnInput *in,
              BotReport reports[ARENA_MAX_UNITS], BotReport *mind)
{
    bool ready = bot_ensure_program(p);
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
        if (!bot_runs(u, side, pilot)) {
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
