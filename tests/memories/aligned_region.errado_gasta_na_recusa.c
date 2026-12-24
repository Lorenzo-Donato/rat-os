#include "regiao.h"

int pede_alinhado(Regiao *r, int bytes, int a)
{
    int endereco = (r->base + r->usado + a - 1) / a * a;
    int usado = endereco - r->base + bytes;
    r->usado = usado;
    if (usado > r->tamanho) {
        return -1;
    }
    return endereco;
}
