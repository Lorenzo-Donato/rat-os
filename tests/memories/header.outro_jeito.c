#include <stdlib.h>
#include "heap.h"

int arredonda(int bytes)
{
    return (bytes + 7) & ~7;
}

Cabecalho *cabecalho(void *p)
{
    return (Cabecalho *)p - 1;
}

Cabecalho *vizinho(Cabecalho *c)
{
    return (Cabecalho *)((char *)c + sizeof(Cabecalho) + c->tamanho);
}
