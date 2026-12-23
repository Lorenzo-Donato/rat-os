#include "buddy.h"

void buddy_devolve(int *livres, int inicio, int tamanho)
{
    while (tamanho < 256 && livres[((inicio + tamanho) % 256) / 16] == tamanho) {
        livres[((inicio + tamanho) % 256) / 16] = 0;
        tamanho *= 2;
    }
    livres[inicio / 16] = tamanho;
}
