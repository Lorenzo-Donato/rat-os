#include "buddy.h"

int buddy_pede(int *livres, int bytes)
{
    int preciso = 16;
    while (preciso < bytes) {
        preciso *= 2;
    }
    int melhor = -1;
    for (int i = 0; i < 16; i++) {
        if (livres[i] >= preciso && (melhor < 0 || livres[i] < livres[melhor])) {
            melhor = i;
        }
    }
    if (melhor < 0) {
        return -1;
    }
    int inicio = melhor * 16;
    int tamanho = livres[melhor];
    livres[melhor] = 0;
    while (tamanho > preciso) {
        tamanho /= 2;
        livres[(inicio + tamanho) / 16] = tamanho;
    }
    return inicio;
}
