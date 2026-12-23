#include "pool.h"

void pool_abre(Pool *p)
{
    for (int i = 0; i < 8; i++) {
        p->prox[i] = i < 7 ? i + 1 : -1;
    }
    p->livre = 0;
}

int pool_pede(Pool *p)
{
    int vaga = p->livre;
    if (vaga != -1) {
        p->livre = p->prox[vaga];
    }
    return vaga;
}

void pool_devolve(Pool *p, int vaga)
{
    p->prox[vaga] = p->livre;
    p->livre = vaga;
}
