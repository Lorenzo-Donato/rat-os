#include <stdlib.h>
#include "pilha.h"

int *pilha_pede(Pilha *p, int n)
{
    if (p->topo + n + 1 > 64) {
        return NULL;
    }
    int inicio = p->topo;
    p->topo += n + 1;
    p->dados[p->topo - 1] = inicio;
    return &p->dados[inicio];
}

void pilha_devolve(Pilha *p)
{
    if (p->topo > 0) {
        p->topo = p->dados[p->topo - 1];
    }
}
