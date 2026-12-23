#include "arena.h"

int arena_marca(Arena *a)
{
    return a->usado;
}

void arena_volta(Arena *a, int marca)
{
    if (marca >= 0 && marca <= a->usado) {
        a->usado = marca;
    }
}
