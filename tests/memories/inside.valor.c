#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int n = ler();
    int *v = malloc(n * sizeof(int));
    if (v == NULL) {
        return 1;
    }
    int *maior = v;
    for (int i = 0; i < n; i++) {
        v[i] = ler();
        if (v[i] > *maior) {
            maior = &v[i];
        }
    }
    int valor = *maior;
    free(v);
    printf("%d\n", valor);
    return 0;
}
