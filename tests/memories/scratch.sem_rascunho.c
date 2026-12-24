#include <stdio.h>

int main(void)
{
    int n = ler();
    for (int i = 0; i < n; i++) {
        int soma = 0;
        for (int x = ler(); x > 0; x /= 10) {
            soma += x % 10;
        }
        printf("%d ", soma);
    }
    printf("\n");
    return 0;
}
