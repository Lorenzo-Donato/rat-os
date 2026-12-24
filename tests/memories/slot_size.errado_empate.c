#include "vagas.h"

int custo(const int *pedidos, int n, int vaga)
{
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += (pedidos[i] + vaga - 1) / vaga * (vaga + 4);
    }
    return total;
}

int melhor_vaga(const int *pedidos, int n, const int *opcoes, int m)
{
    int melhor = opcoes[0];
    for (int i = 1; i < m; i++) {
        if (custo(pedidos, n, opcoes[i]) <= custo(pedidos, n, melhor)) {
            melhor = opcoes[i];
        }
    }
    return melhor;
}
