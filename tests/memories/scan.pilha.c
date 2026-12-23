#include "ratos.h"

static int voltaram[MAX_RATOS];
static int quantas = 0;
static int novas = 0;

int cria_rato(void)
{
    if (quantas > 0) {
        quantas--;
        return voltaram[quantas];
    }
    if (novas == MAX_RATOS) {
        return -1;
    }
    novas++;
    return novas - 1;
}

void destroi_rato(int vaga)
{
    voltaram[quantas] = vaga;
    quantas++;
}
