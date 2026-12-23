#include "mapa.h"

int proxima(unsigned mapa, int desde)
{
    int i = desde;
    mapa = mapa >> desde;
    if (mapa == 0) {
        return -1;
    }
    if ((mapa & 0xFFFF) == 0) {
        i += 16;
        mapa = mapa >> 16;
    }
    if ((mapa & 0xFF) == 0) {
        i += 8;
        mapa = mapa >> 8;
    }
    if ((mapa & 0xF) == 0) {
        i += 4;
        mapa = mapa >> 4;
    }
    if ((mapa & 3) == 0) {
        i += 2;
        mapa = mapa >> 2;
    }
    return i + ((mapa & 1) == 0);
}
