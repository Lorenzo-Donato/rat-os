#include <string.h>
#include "rato.h"

int grava(const Rato *r, char *saida)
{
    memcpy(saida, r, sizeof(Rato));
    return sizeof(Rato);
}

void le(const char *entrada, Rato *r)
{
    memcpy(r, entrada, sizeof(Rato));
}
