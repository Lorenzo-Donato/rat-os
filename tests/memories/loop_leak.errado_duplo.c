#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int fileiras = ler();
    int *fileira = NULL;
    for (int f = 0; f < fileiras; f++) {
        int n = ler();
        fileira = malloc(n * sizeof(int));
        if (fileira == NULL) {
            return 1;
        }
        int soma = 0;
        for (int i = 0; i < n; i++) {
            fileira[i] = ler();
            soma += fileira[i];
        }
        printf("%d ", soma);
        free(fileira);
    }
    printf("\n");
    free(fileira);
    return 0;
}
