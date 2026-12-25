#include "arena/signs.h"

#include "arena/arena.h"

static void reached(Signs *s, Sign sign, int value)
{
    if (value > s->most[sign]) {
        s->most[sign] = value;
    }
}

static void note_rats(Signs *s, const Arena *a)
{
    int rats = 0, soldiers = 0;
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (!u->alive || u->side != SIDE_COLONY) {
            continue;
        }
        rats++;
        soldiers += u->kind == UNIT_SOLDIER;
        if (!s->stood[u->y][u->x]) {
            s->stood[u->y][u->x] = true;
            s->most[SIGN_CELLS]++;
        }
    }
    reached(s, SIGN_RATS, rats);
    reached(s, SIGN_SOLDIERS, soldiers);
}

static int works_of(const Arena *a)
{
    int count = 0;
    for (int i = 0; i < a->building_count; i++) {
        count += a->buildings[i].kind != KIND_NONE && a->buildings[i].side == SIDE_COLONY && a->buildings[i].work == 0;
    }
    return count;
}

static void note_board(Signs *s, const Colony *c)
{
    int count = 0;
    for (int i = 0; i < ARENA_SHARED_MAX; i++) {
        count += c->shared[i] != 0;
        reached(s, SIGN_PACKED, c->shared[i]);
    }
    reached(s, SIGN_NOTES, count);
}

void signs_note(Signs *s, const Arena *a)
{
    const Colony *home = &a->colony[SIDE_COLONY];
    note_rats(s, a);
    reached(s, SIGN_GATHERED, home->stats.gathered);
    reached(s, SIGN_STORED, home->stored);
    reached(s, SIGN_BEATEN, home->stats.beaten > a->defeated ? home->stats.beaten : a->defeated);
    reached(s, SIGN_STAGES, arena_progress(a));
    reached(s, SIGN_WORKS, works_of(a));
    reached(s, SIGN_WOOD, home->stats.hauled[MAT_WOOD]);
    note_board(s, home);
}

bool signs_met(const Signs *s, SignGoal g)
{
    return g.sign != SIGN_NONE && s->most[g.sign] >= g.goal;
}
