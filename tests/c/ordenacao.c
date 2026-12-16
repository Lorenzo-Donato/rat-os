#include <stdio.h>

void troca(int *a, int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

void ordena(int *v, int n)
{
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (v[j] > v[j + 1]) {
                troca(&v[j], &v[j + 1]);
            }
        }
    }
}

int main(void)
{
    int v[8] = {5, -3, 9, 0, 2, 2, 100, -40};
    ordena(v, sizeof v / sizeof v[0]);
    for (int i = 0; i < 8; i++) {
        printf("%d ", v[i]);
    }
    printf("\n");
    return v[7];
}
