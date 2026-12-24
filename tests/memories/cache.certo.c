#include "cache.h"

int faltas(const int *enderecos, int n, int casas)
{
    int casa[8];
    int total = 0;
    for (int i = 0; i < casas; i++) {
        casa[i] = -1;
    }
    for (int i = 0; i < n; i++) {
        int linha = enderecos[i] / 64;
        if (casa[linha % casas] != linha) {
            casa[linha % casas] = linha;
            total++;
        }
    }
    return total;
}
