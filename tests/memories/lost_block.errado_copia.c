#include <stdio.h>
#include <stdlib.h>

void cria(int **v, int n)
{
    int *novo = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        novo[i] = i * i;
    }
    v = &novo;
}

int main(void)
{
    int n = ler();
    int *v = NULL;
    cria(&v, n);
    int soma = 0;
    for (int i = 0; i < n; i++) {
        soma += v[i];
    }
    printf("%d\n", soma);
    free(v);
    return 0;
}
