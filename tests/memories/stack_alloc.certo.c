#include <stdlib.h>
#include "pilha.h"

int *pilha_pede(Pilha *p, int n)
{
    if (p->topo + n + 1 > 64) {
        return NULL;
    }
    p->dados[p->topo] = p->ultimo;
    p->ultimo = p->topo;
    p->topo += n + 1;
    return &p->dados[p->ultimo + 1];
}

void pilha_devolve(Pilha *p)
{
    if (p->ultimo == -1) {
        return;
    }
    p->topo = p->ultimo;
    p->ultimo = p->dados[p->ultimo];
}
