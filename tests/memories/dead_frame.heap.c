#include <stdio.h>
#include <stdlib.h>

int *quadrados(int vezes)
{
    int *v = malloc(5 * sizeof(int));
    if (v == NULL) {
        return NULL;
    }
    for (int i = 0; i < 5; i++) {
        v[i] = vezes * (i + 1) * (i + 1);
    }
    return v;
}

int main(void)
{
    int *q = quadrados(ler());
    for (int i = 0; i < 5; i++) {
        printf("%d ", q[i]);
    }
    printf("\n");
    free(q);
    return 0;
}
