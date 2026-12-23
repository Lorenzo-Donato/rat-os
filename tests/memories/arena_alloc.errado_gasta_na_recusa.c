#include <stdlib.h>
#include "arena.h"

void *arena_alloc(Arena *a, int bytes)
{
    int inicio = (a->usado + 3) / 4 * 4;
    a->usado = inicio;
    if (inicio + bytes > a->capacidade) {
        return NULL;
    }
    a->usado = inicio + bytes;
    return a->base + inicio;
}
