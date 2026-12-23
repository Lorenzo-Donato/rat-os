#include <stdio.h>

int main(void)
{
    int n = ler();
    int soma = 0;
    int maior = 0;
    for (int i = 0; i < n; i++) {
        int x = ler();
        soma += x;
        maior = x > maior ? x : maior;
    }
    printf("%d %d\n", soma / n, maior);
    return 0;
}
