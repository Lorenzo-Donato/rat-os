#include <stdio.h>

static int prox[4] = {1, 2, 3, -1}; // a vaga livre depois desta
static int livre = 0;

int pede(void)
{
    int vaga = livre;
    if (vaga != -1) {
        livre = prox[vaga];
    }
    return vaga;
}

void devolve(int vaga)
{
    if (livre == vaga) {
        return;
    }
    prox[vaga] = livre;
    livre = vaga;
}

int main(void)
{
    static int vida[4];
    int rato = pede();
    vida[rato] = 10 - ler();
    if (vida[rato] <= 0) {
        devolve(rato); // morreu no golpe
    }
    // fim do turno: recolhe quem morreu
    if (vida[rato] <= 0) {
        devolve(rato);
    }
    int a = pede();
    int b = pede();
    vida[a] = ler();
    vida[b] = ler();
    printf("%d %d\n", vida[a], vida[b]);
    return 0;
}
