#include "arena.h"

int arena_marca(Arena *a)
{
    return a->usado;
}

void arena_volta(Arena *a, int marca)
{
    a->usado = marca;
}
