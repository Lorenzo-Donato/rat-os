#include <stdio.h>
#include <stdlib.h>

int *quadrados(int vezes)
{
    static int v[5];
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
    return 0;
}
