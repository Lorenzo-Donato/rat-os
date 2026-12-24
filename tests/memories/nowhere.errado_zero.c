#include <stdio.h>

int main(void)
{
    int v[50];
    int n = ler();
    int zero = 0;
    int *maior = &zero;
    for (int i = 0; i < n; i++) {
        v[i] = ler();
        if (v[i] > *maior) {
            maior = &v[i];
        }
    }
    printf("%d %d\n", *maior, (int)(maior - v));
    return 0;
}
