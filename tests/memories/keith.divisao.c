#include "keith.h"

int potencia(int bytes)
{
    int p = 16;
    while (p < bytes) {
        p *= 2;
    }
    return p;
}

int pagina(int endereco)
{
    return endereco / 4096 * 4096;
}

int vaga(int endereco, int tamanho)
{
    return endereco % 4096 / tamanho;
}
