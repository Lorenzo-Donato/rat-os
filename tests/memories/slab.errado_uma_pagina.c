#include "slab.h"

int slab_pede(Slab *s)
{
    for (int p = 0; p < 1; p++) {
        for (int v = 0; v < 8; v++) {
            if (!(s->usadas[p] >> v & 1)) {
                s->usadas[p] |= 1u << v;
                return p * 8 + v;
            }
        }
    }
    return -1;
}

void slab_devolve(Slab *s, int vaga)
{
    s->usadas[vaga / 8] &= ~(1u << vaga % 8);
}
