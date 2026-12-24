#include <string.h>
#include "rato.h"

int grava(const Rato *r, char *saida)
{
    saida[0] = r->tipo;
    memcpy(saida + 1, &r->vida, sizeof(r->vida));
    memcpy(saida + 5, &r->nivel, sizeof(r->nivel));
    return 7;
}

void le(const char *entrada, Rato *r)
{
    r->tipo = entrada[0];
    memcpy(&r->vida, entrada + 1, sizeof(r->vida));
    memcpy(&r->nivel, entrada + 5, sizeof(r->nivel));
}
