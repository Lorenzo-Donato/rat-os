#include "buddy.h"

void buddy_devolve(int *livres, int inicio, int tamanho)
{
    int parceiro = inicio / tamanho % 2 == 0 ? inicio + tamanho : inicio - tamanho;
    if (tamanho == 256 || livres[parceiro / 16] != tamanho) {
        livres[inicio / 16] = tamanho;
        return;
    }
    livres[parceiro / 16] = 0;
    buddy_devolve(livres, parceiro < inicio ? parceiro : inicio, tamanho * 2);
}
