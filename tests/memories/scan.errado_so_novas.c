#include "ratos.h"

static int novas = 0;

int cria_rato(void)
{
    return novas < MAX_RATOS ? novas++ : -1;
}

void destroi_rato(int vaga)
{
}
