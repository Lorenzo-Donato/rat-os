#include <stdio.h>
#include <stdlib.h>

int *copia_pares(int *v, int n, int *quantos)
{
    int *saida = malloc(n * sizeof(int));
    *quantos = 0;
    for (int i = 0; i < n; i++) {
        if (v[i] % 2 == 0) {
            saida[*quantos] = v[i];
            *quantos += 1;
        }
    }
    return saida;
}

int main(void)
{
    int v[] = {4, 7, 10, 11, 12};
    int n;
    int *pares = copia_pares(v, 5, &n);
    int *zeros = calloc(3, sizeof(int));
    for (int *p = pares; p < pares + n; p++) {
        printf("%d ", *p);
    }
    printf("%d %d\n", n, zeros[2]);
    free(pares);
    free(zeros);
    return 0;
}
