#include <stdlib.h>
#include "heap.h"

typedef struct {
    int tamanho;
    int livre;
} Cabecalho;

Cabecalho *em(int byte)
{
    return (Cabecalho *)((char *)heap + byte);
}

void *meu_malloc(int bytes)
{
    int tamanho = (bytes + 7) / 8 * 8;
    int byte = 0;
    if (heap[0] == 0) {
        heap[0] = 248;
        heap[1] = 1;
    }
    while (byte < 256) {
        Cabecalho *c = em(byte);
        int fim = byte + 8 + c->tamanho;
        while (c->livre && fim < 256) {
            Cabecalho *v = em(fim);
            if (!v->livre) {
                break;
            }
            c->tamanho += 8 + v->tamanho;
            fim = byte + 8 + c->tamanho;
        }
        int sobra = c->tamanho - tamanho;
        if (c->livre && sobra >= 0) {
            if (sobra >= 16) {
                Cabecalho *resto = em(byte + 8 + tamanho);
                resto->tamanho = sobra - 8;
                resto->livre = 1;
                c->tamanho = tamanho;
            }
            c->livre = 0;
            return c + 1;
        }
        byte = fim;
    }
    return NULL;
}

void meu_free(void *p)
{
    Cabecalho *c = (Cabecalho *)p - 1;
    c->livre = 1;
}
