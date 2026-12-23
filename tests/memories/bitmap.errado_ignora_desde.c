#include "mapa.h"

int proxima(unsigned mapa, int desde)
{
    int i = 0;
    while (i < 32 && !(mapa >> i & 1)) {
        i++;
    }
    return i < 32 ? i : -1;
}
