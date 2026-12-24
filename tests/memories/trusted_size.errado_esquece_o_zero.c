#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char nome[8];
    int n = ler();
    char *arquivo = malloc(n);
    if (arquivo == NULL) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        arquivo[i] = ler();
    }
    int tamanho = arquivo[0];
    if (tamanho < 0 || tamanho > n - 1 || tamanho > 8) {
        printf("-1\n");
        free(arquivo);
        return 0;
    }
    for (int i = 0; i < tamanho; i++) {
        nome[i] = arquivo[1 + i];
    }
    nome[tamanho] = 0;
    printf("%s\n", nome);
    free(arquivo);
    return 0;
}
