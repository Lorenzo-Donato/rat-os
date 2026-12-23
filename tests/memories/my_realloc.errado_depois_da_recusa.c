#include <stdlib.h>
#include <string.h>
#include "heap.h"

void *meu_realloc(void *p, int bytes)
{
    Cabecalho *antigo = (Cabecalho *)((char *)p - sizeof(Cabecalho));
    int copia = antigo->tamanho < bytes ? antigo->tamanho : bytes;
    void *novo = meu_malloc(bytes);
    if (novo == NULL) {
        meu_free(p);
        return NULL;
    }
    memcpy(novo, p, copia);
    return novo;
}
