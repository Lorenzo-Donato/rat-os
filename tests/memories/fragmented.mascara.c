#include "blocos.h"

static unsigned int mascara(int n)
{
    return n == 32 ? ~0u : (1u << n) - 1;
}

int pede_blocos(unsigned int *mapa, int n)
{
    for (int i = 0; i + n <= 32; i++) {
        unsigned int bits = mascara(n) << i;
        if ((*mapa & bits) == 0) {
            *mapa |= bits;
            return i;
        }
    }
    return -1;
}

void devolve_blocos(unsigned int *mapa, int inicio, int n)
{
    *mapa &= ~(mascara(n) << inicio);
}
