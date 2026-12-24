#include <stdio.h>

int main(void)
{
    int n = ler();
    int soma = 0;
    for (int i = 0; i < n; i++) {
        soma += ler();
    }
    printf("%d\n", soma);
    return 0;
}
