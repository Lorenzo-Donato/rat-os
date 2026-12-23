#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char nome[24];
    int n = ler();
    for (int i = 0; i < n; i++) {
        nome[i] = 'a' + ler();
    }
    nome[n] = '\0';

    char *copia = malloc(strlen(nome) + 1);
    if (copia == NULL) {
        return 1;
    }
    strcpy(copia, nome);
    printf("%s %d\n", copia, strlen(copia));
    free(copia);
    return 0;
}
