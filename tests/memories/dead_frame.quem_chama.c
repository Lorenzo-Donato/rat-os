#include <stdio.h>
#include <stdlib.h>

void quadrados(int *v, int vezes)
{
    for (int i = 0; i < 5; i++) {
        v[i] = vezes * (i + 1) * (i + 1);
    }
}

int main(void)
{
    int q[5];
    quadrados(q, ler());
    for (int i = 0; i < 5; i++) {
        printf("%d ", q[i]);
    }
    printf("\n");
    return 0;
}
