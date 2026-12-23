#include <stdlib.h>
#include "heap.h"

/* as quatro primeiras casas guardam, um bit por casa, o que está em uso e onde cada bloco acaba */
void *meu_malloc(int bytes)
{
    int casas = (bytes + 3) / 4;
    int seguidas = 0;
    for (int i = 4; i < 64; i++) {
        int usada = heap[i / 32] >> i % 32 & 1;
        seguidas = usada ? 0 : seguidas + 1;
        if (seguidas == casas) {
            for (int k = i - casas + 1; k <= i; k++) {
                heap[k / 32] |= 1 << k % 32;
            }
            heap[2 + i / 32] |= 1 << i % 32;
            return heap + i - casas + 1;
        }
    }
    return NULL;
}

void meu_free(void *p)
{
    int i = (int *)p - heap;
    int fim = 0;
    while (!fim) {
        fim = heap[2 + i / 32] >> i % 32 & 1;
        heap[i / 32] &= ~(1 << i % 32);
        heap[2 + i / 32] &= ~(1 << i % 32);
        i++;
    }
}
