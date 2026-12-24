#include "blocos.h"

int pede_blocos(unsigned int *mapa, int n)
{
    int seguidos = 0;
    for (int i = 0; i < 32; i++) {
        seguidos = *mapa >> i & 1 ? 0 : seguidos + 1;
        if (seguidos == n) {
            int inicio = i - n + 1;
            for (int k = inicio; k <= i; k++) {
                *mapa |= 1u << k;
            }
            return inicio;
        }
    }
    return -1;
}

void devolve_blocos(unsigned int *mapa, int inicio, int n)
{
    for (int k = inicio; k < inicio + n; k++) {
        *mapa &= ~(1u << k);
    }
}
