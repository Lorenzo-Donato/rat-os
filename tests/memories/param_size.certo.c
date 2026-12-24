#include <stdio.h>

int soma(const int *v, int n)
{
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += v[i];
    }
    return total;
}

int main(void)
{
    int v[6];
    for (int i = 0; i < 6; i++) {
        v[i] = ler();
    }
    printf("%d\n", soma(v, sizeof v / sizeof v[0]));
    return 0;
}
