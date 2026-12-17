#include "arena/rules.h"

#include <string.h>

/* More room on the colony's board. The first ARENA_SHARED ints are
 * everyone's, always; an archive adds blocks that somebody has to ask
 * for and give back, and the ones in use cost upkeep: it is malloc and
 * free for what must last from one turn to the next. */

#define SHELF 256 /* ints per level */

int archive_size(const Arena *a, Side side)
{
    int n = ARENA_SHARED;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        n += b->kind == BUILD_ARCHIVE && b->side == side && b->work == 0 ? SHELF * b->level : 0;
    }
    return n < ARENA_SHARED_MAX ? n : ARENA_SHARED_MAX;
}

int archive_grab(Arena *a, Side side, int n)
{
    Colony *c = &a->colony[side];
    const int size = archive_size(a, side);
    int at = ARENA_SHARED;
    while (n > 0 && at + n <= size) {
        int hole = 0;
        while (hole < n && c->grabbed[at + hole] == 0) {
            hole++;
        }
        if (hole == n) {
            c->grabbed[at] = (uint16_t)n;
            c->held += n;
            memset(&c->shared[at], 0, sizeof c->shared[0] * (size_t)n);
            return at;
        }
        at += hole + c->grabbed[at + hole];
    }
    return -1;
}

bool archive_release(Arena *a, Side side, int at)
{
    Colony *c = &a->colony[side];
    if (at < ARENA_SHARED || at >= ARENA_SHARED_MAX || c->grabbed[at] == 0) {
        return false;
    }
    c->held -= c->grabbed[at];
    c->grabbed[at] = 0;
    return true;
}

bool archive_holds(const Arena *a, Side side, int i)
{
    const Colony *c = &a->colony[side];
    for (int at = i; at >= ARENA_SHARED && at < ARENA_SHARED_MAX; at--) {
        if (c->grabbed[at] != 0) {
            return at + c->grabbed[at] > i;
        }
    }
    return false;
}
