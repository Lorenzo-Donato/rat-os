#include <stdlib.h>
#include "heap.h"

int arredonda(int bytes)
{
    return (bytes + 7) / 8 * 8;
}

Cabecalho *cabecalho(void *p)
{
    return (Cabecalho *)((char *)p - sizeof(Cabecalho));
}

Cabecalho *vizinho(Cabecalho *c)
{
    return c + 1 + c->tamanho;
}
