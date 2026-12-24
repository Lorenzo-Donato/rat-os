#include <stdio.h>

int main(void)
{
    int n = ler();
    unsigned int soma = 0;
    for (int i = 0; i < n; i++) {
        soma = (soma + ler()) & 255;
    }
    printf("%d\n", soma);
    return 0;
}
