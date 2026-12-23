#include "mapa.h"

int proxima(unsigned mapa, int desde)
{
    mapa = mapa >> desde << desde;
    if (mapa == 0) {
        return -1;
    }
    int i = 0;
    for (int metade = 16; metade > 0; metade /= 2) {
        if ((mapa & ((1u << metade) - 1)) == 0) {
            mapa = mapa >> metade;
            i += metade;
        }
    }
    return i;
}
