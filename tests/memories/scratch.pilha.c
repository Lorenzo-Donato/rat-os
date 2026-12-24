#include <stdio.h>
#include <stdlib.h>

int soma_digitos(int x)
{
    int digitos[10];
    int n = 0;
    int soma = 0;
    while (x > 0) {
        digitos[n] = x % 10;
        n++;
        x /= 10;
    }
    for (int i = 0; i < n; i++) {
        soma += digitos[i];
    }
    return soma;
}

int main(void)
{
    int n = ler();
    for (int i = 0; i < n; i++) {
        printf("%d ", soma_digitos(ler()));
    }
    printf("\n");
    return 0;
}
