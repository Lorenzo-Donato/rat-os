#include <stdio.h>

int soma(int v[])
{
    int total = 0;
    int n = sizeof v;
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
    printf("%d\n", soma(v));
    return 0;
}
