#include "blocos.h"

int compacta(char *memoria, Bloco *blocos, int n)
{
    int marca = 0;
    for (int i = 0; i < n; i++) {
        if (blocos[i].vivo) {
            for (int k = blocos[i].tamanho - 1; k >= 0; k--) {
                memoria[marca + k] = memoria[blocos[i].inicio + k];
            }
            blocos[i].inicio = marca;
            marca += blocos[i].tamanho;
        }
    }
    return marca;
}
