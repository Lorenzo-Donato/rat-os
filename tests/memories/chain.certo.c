#include <stdlib.h>
#include "arena.h"

int *arena_pede(Arena *a, int n)
{
    if (a->atual == NULL || a->atual->usado + n > 16) {
        Bloco *novo = malloc(sizeof(Bloco));
        if (novo == NULL) {
            return NULL;
        }
        novo->prox = a->atual;
        novo->usado = 0;
        a->atual = novo;
    }
    int *p = &a->atual->dados[a->atual->usado];
    a->atual->usado += n;
    return p;
}

void arena_solta(Arena *a)
{
    while (a->atual != NULL) {
        Bloco *prox = a->atual->prox;
        free(a->atual);
        a->atual = prox;
    }
}
