#include "rato.h"

int grava(const Rato *r, char *saida)
{
    saida[0] = r->tipo;
    for (int k = 0; k < 4; k++) {
        saida[1 + k] = r->vida >> 8 * k & 255;
    }
    for (int k = 0; k < 2; k++) {
        saida[5 + k] = r->nivel >> 8 * k & 255;
    }
    return 7;
}

void le(const char *entrada, Rato *r)
{
    unsigned int vida = 0;
    unsigned int nivel = 0;
    for (int k = 0; k < 4; k++) {
        vida |= (unsigned int)(entrada[1 + k] & 255) << 8 * k;
    }
    for (int k = 0; k < 2; k++) {
        nivel |= (unsigned int)(entrada[5 + k] & 255) << 8 * k;
    }
    r->tipo = entrada[0];
    r->vida = (int)vida;
    r->nivel = (short)nivel;
}
