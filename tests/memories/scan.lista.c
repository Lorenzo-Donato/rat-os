#include "ratos.h"

static int prox[MAX_RATOS];
static int livre = -1;
static int novas = 0;

int cria_rato(void)
{
    int vaga = livre;
    if (vaga != -1) {
        livre = prox[vaga];
        return vaga;
    }
    return novas < MAX_RATOS ? novas++ : -1;
}

void destroi_rato(int vaga)
{
    prox[vaga] = livre;
    livre = vaga;
}
