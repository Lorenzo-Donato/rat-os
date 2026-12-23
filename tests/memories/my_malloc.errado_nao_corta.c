#include <stdlib.h>
#include "heap.h"

void *meu_malloc(int bytes)
{
    int tamanho = (bytes + 7) / 8 * 8;
    int byte = 0;
    while (byte < 256) {
        Cabecalho *c = (Cabecalho *)((char *)heap + byte);
        int sobra = c->tamanho - tamanho;
        if (c->livre && sobra >= 0) {
            if (sobra >= 1000) {
                Cabecalho *resto = (Cabecalho *)((char *)c + 8 + tamanho);
                resto->tamanho = sobra - 8;
                resto->livre = 1;
                c->tamanho = tamanho;
            }
            c->livre = 0;
            return c + 1;
        }
        byte += c->tamanho + 8;
    }
    return NULL;
}
