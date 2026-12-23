#include <stdlib.h>
#include "heap.h"

void meu_free(void *p)
{
    if (p != NULL) {
        Cabecalho *c = (Cabecalho *)p - 1;
        c->livre = 1;
    }
}
