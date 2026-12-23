#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int n = ler();
    int *v = malloc(n * sizeof(int));
    if (v == NULL) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        v[i] = ler();
    }
    int *maior = realloc(v, (n + 1) * sizeof(int));
    if (maior == NULL) {
        free(v);
        return 1;
    }
    v = maior;
    v[n] = ler();
    int soma = 0;
    for (int i = 0; i <= n; i++) {
        soma += v[i];
    }
    printf("%d\n", soma);
    free(v);
    return 0;
}
