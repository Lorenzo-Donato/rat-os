#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int fileiras = ler();
    int *fileira = NULL;
    for (int f = 0; f < fileiras; f++) {
        int n = ler();
        int *maior = realloc(fileira, n * sizeof(int));
        if (maior == NULL) {
            free(fileira);
            return 1;
        }
        fileira = maior;
        int soma = 0;
        for (int i = 0; i < n; i++) {
            fileira[i] = ler();
            soma += fileira[i];
        }
        printf("%d ", soma);
    }
    printf("\n");
    free(fileira);
    return 0;
}
