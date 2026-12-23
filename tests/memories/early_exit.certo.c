#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int n = ler();
    int *v = malloc(n * sizeof(int));
    if (v == NULL) {
        return 1;
    }
    int soma = 0;
    for (int i = 0; i < n; i++) {
        v[i] = ler();
        if (v[i] < 0) {
            printf("-1\n");
            free(v);
            return 0;
        }
        soma += v[i];
    }
    printf("%d\n", soma);
    free(v);
    return 0;
}
