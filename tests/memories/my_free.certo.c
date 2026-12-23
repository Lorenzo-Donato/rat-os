#include <stdlib.h>
#include "heap.h"

void meu_free(void *p)
{
    if (p == NULL) {
        return;
    }
    Cabecalho *c = (Cabecalho *)p - 1;
    c->livre = 1;
    int byte = 0;
    while (byte < 256) {
        c = (Cabecalho *)((char *)heap + byte);
        int fim = byte + 8 + c->tamanho;
        Cabecalho *v = (Cabecalho *)((char *)heap + fim);
        if (c->livre && fim < 256 && v->livre) {
            c->tamanho += 8 + v->tamanho;
        } else {
            byte = fim;
        }
    }
}
