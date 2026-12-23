#include <stdlib.h>
#include "heap.h"

static int usado = 0;

void *meu_malloc(int bytes)
{
    if (usado + bytes > 256) {
        return NULL;
    }
    char *p = (char *)heap + usado;
    usado += (bytes + 3) / 4 * 4;
    return p;
}

void meu_free(void *p)
{
}
