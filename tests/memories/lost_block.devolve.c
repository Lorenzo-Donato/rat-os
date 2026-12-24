#include <stdio.h>
#include <stdlib.h>

int *cria(int n)
{
    int *v = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        v[i] = i * i;
    }
    return v;
}

int main(void)
{
    int n = ler();
    int *v = NULL;
    v = cria(n);
    int soma = 0;
    for (int i = 0; i < n; i++) {
        soma += v[i];
    }
    printf("%d\n", soma);
    free(v);
    return 0;
}
