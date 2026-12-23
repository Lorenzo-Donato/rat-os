#include "pool.h"

void pool_abre(Pool *p)
{
    for (int i = 0; i < 8; i++) {
        p->prox[i] = 1;
    }
}

int pool_pede(Pool *p)
{
    for (int i = 7; i >= 0; i--) {
        if (p->prox[i]) {
            p->prox[i] = 0;
            return i;
        }
    }
    return -1;
}

void pool_devolve(Pool *p, int vaga)
{
    p->prox[vaga] = 1;
}
