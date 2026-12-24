#include "keith.h"

int potencia(int bytes)
{
    int p = 16;
    while (p <= bytes) {
        p <<= 1;
    }
    return p;
}

int pagina(int endereco)
{
    return endereco & ~4095;
}

int vaga(int endereco, int tamanho)
{
    return (endereco & 4095) / tamanho;
}
