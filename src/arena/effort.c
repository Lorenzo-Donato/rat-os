#include "arena/rules.h"

/* What a rat's body pays. Every step and every piece of work takes
 * breath, twice as much under a heavy load, and a turn standing still
 * gives some back. A rat out of breath is refused: it stops, rests and
 * goes on, so a program that never looks at breath() loses about one
 * turn in five on long walks, and one that stops by the nest, an inn or
 * a kitchen loses none. Only in battles. */

enum {
    RESTS = 4,              /* breath back in an idle turn */
    INN_RESTS = 8,          /* more, beside an inn */
    STONE_WEIGHS = 2,
};

int arena_weight(const Unit *u)
{
    return u->cargo * (u->load == MAT_STONE ? STONE_WEIGHS : 1);
}

int arena_breath_max(const Unit *u)
{
    return kind_facts(u->kind)->breath + worn(u, ITEM_FLASK);
}

void effort_give(Unit *u, int breath)
{
    int most = arena_breath_max(u);
    u->breath = u->breath + breath < most ? u->breath + breath : most;
}

static int effort_of(const Unit *u, const Intent *in)
{
    const int boots = worn(u, ITEM_BOOTS); /* 1: no load is heavy; 2: steps are free */
    const bool heavy = arena_weight(u) > kind_facts(u->kind)->strength && boots == 0;
    switch (in->kind) {
    case ACT_MOVE: return boots >= 2 ? 0 : heavy ? 2 : 1;
    case ACT_DIG:
    case ACT_ATTACK: return 2;
    case ACT_GATHER:
    case ACT_BUILD:
    case ACT_REINFORCE:
    case ACT_REPAIR:
    case ACT_SALVAGE:
    case ACT_DISARM:
    case ACT_SET_TRAP: return 1;
    default: return 0;
    }
}

ArenaRefusal effort_check(const Arena *a, const Unit *u, const Intent *in)
{
    bool counts = a->goal_kind == GOAL_RIVAL && side_is_colony(u->side);
    return counts && u->breath < effort_of(u, in) ? REFUSE_TIRED : REFUSE_NONE;
}

static bool beside_inn(const Arena *a, const Unit *u)
{
    for (int d = 0; d < DIR_COUNT; d++) {
        int b = arena_building_at(a, u->x + dir_dx(d), u->y + dir_dy(d));
        if (b >= 0 && a->buildings[b].kind == BUILD_INN && a->buildings[b].side == u->side && a->buildings[b].work == 0) {
            return true;
        }
    }
    return false;
}

void effort_spend(Arena *a, const Intent *acts)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!u->alive || !side_is_colony(u->side)) {
            continue;
        }
        if (acts[i].kind == ACT_NONE || acts[i].kind == ACT_STAY) {
            effort_give(u, RESTS + (beside_inn(a, u) ? INN_RESTS : 0));
        } else {
            u->breath -= effort_of(u, &acts[i]);
        }
    }
}
