/* A number for the whole state of an arena, and what a turn woke up. */
#include "arena/rules.h"

#include <string.h>

/* FNV-1a over every field that matters for the rules. */
static uint32_t fnv(uint32_t h, const void *data, size_t n)
{
    const uint8_t *p = data;
    for (size_t i = 0; i < n; i++) {
        h = (h ^ p[i]) * 16777619u;
    }
    return h;
}

/* The same for numbers of 32 bits, by their value: the low byte goes first
 * on every machine, so a saved match has one number everywhere. */
static uint32_t fnv32(uint32_t h, const void *data, size_t n)
{
    const uint8_t *p = data;
    for (size_t i = 0; i + 4 <= n; i += 4) {
        uint32_t v;
        memcpy(&v, p + i, sizeof v);
        for (int k = 0; k < 32; k += 8) {
            h = (h ^ (v >> k & 0xFFu)) * 16777619u;
        }
    }
    return h;
}

uint32_t arena_hash(const Arena *a)
{
    uint32_t h = 2166136261u;
    h = fnv32(h, &a->turn, sizeof a->turn);
    for (int c = 0; c < COLONIES; c++) {
        const Colony *o = &a->colony[c];
        int fields[] = {o->stored, o->nest_hp, o->debt, o->tech[0], o->tech[1], o->tech[2], o->tech[3],
                        o->charge, (int)o->spell, o->spell_left, o->goods[0], o->goods[1], o->goods[2],
                        (int)o->job.item, o->job.work, (int)o->vocation, o->held, o->monument, (int)o->stats.mastered,
                        (int)o->run.modules, o->run.seals, o->run.solved, o->run.slips, o->run.offer[0]};
        h = fnv32(h, fields, sizeof fields);
        h = fnv32(h, o->run.lit, sizeof o->run.lit);
    }
    h = fnv32(h, &a->luck, sizeof a->luck);
    int round[] = {a->round, (int)a->now, (int)a->next, (int)a->on_sale};
    h = fnv32(h, round, sizeof round);
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        int fields[] = {(int)b->kind, (int)b->side, b->x, b->y, b->hp, b->level, b->work};
        h = fnv32(h, fields, sizeof fields);
    }
    h = fnv32(h, &a->rng, sizeof a->rng);
    h = fnv(h, a->tile, sizeof a->tile);
    h = fnv(h, a->amount, sizeof a->amount);
    h = fnv32(h, &a->find_luck, sizeof a->find_luck);
    for (int i = 0; i < a->find_count; i++) {
        const Find *f = &a->finds[i];
        int fields[] = {(int)f->item, f->quality, f->x, f->y, f->gone, f->known[SIDE_COLONY], f->known[SIDE_RIVAL]};
        h = fnv32(h, fields, sizeof fields);
    }
    h = fnv32(h, &a->trap_luck, sizeof a->trap_luck);
    for (int i = 0; i < a->trap_count; i++) {
        const Trap *t = &a->traps[i];
        int fields[] = {(int)t->kind, t->x, t->y, t->owner, t->uses, t->fade, (int)t->rotted, t->gone, t->known[SIDE_COLONY], t->known[SIDE_RIVAL]};
        h = fnv32(h, fields, sizeof fields);
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        int fields[] = {u->id, u->alive, u->x, u->y, u->hp, u->cargo, (int)u->side, (int)u->kind, u->stunned, u->heat,
                        (int)u->load, u->breath, (int)u->item, u->quality, u->jammed};
        h = fnv32(h, fields, sizeof fields);
    }
    if (a->field.enabled) {
        h = fnv32(h, &a->field, sizeof a->field);
        if (a->field.enabled >= 2) h = fnv32(h, &a->evolution, sizeof a->evolution);
        if (a->w == 32 && a->spawn_count > 2) {
            h = fnv32(h, a->spawn_x, sizeof a->spawn_x);
            h = fnv32(h, a->spawn_y, sizeof a->spawn_y);
        }
    }
    return h;
}

unsigned arena_log_triggers(const Arena *a, const ArenaLog *log)
{
    unsigned flags = 0;
    for (int i = 0; i < log->count; i++) {
        const ArenaEvent *ev = &log->events[i];
        const Unit *o = arena_unit_by_id(a, ev->other);
        bool ours = ev->side == SIDE_COLONY;
        switch (ev->kind) {
        case EV_BITE:
        case EV_SHOT:
            if (o != NULL && o->side == SIDE_COLONY) {
                flags |= STOP_DAMAGE;
            }
            break;
        case EV_ENEMY_SEEN: if (ours) flags |= STOP_ENEMY; break;
        case EV_INVALID:
        case EV_ORDER_REFUSED: if (ours) flags |= STOP_REFUSED; break;
        case EV_SCRIPT_ERROR: if (ours) flags |= STOP_ERROR; break;
        case EV_DEPLETED: if (a->colony[SIDE_COLONY].visible[ev->y][ev->x]) flags |= STOP_DEPLETED; break;
        case EV_DELIVERED: if (ours) flags |= STOP_DELIVERED; break;
        case EV_OUTCOME: flags |= STOP_END; break;
        case EV_ROUND: flags |= STOP_ROUND; break;
        case EV_SLIP: if (ours) flags |= STOP_SLIP; break;
        case EV_SOLVED: if (ours) flags |= STOP_SOLVED; break;
        default: break;
        }
    }
    return flags;
}
