#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *texto = "rato";
    char *palavra = malloc(strlen(texto) + 1);
    if (palavra == NULL) {
        return 1;
    }
    strcpy(palavra, texto);
    int posicao = ler();
    palavra[posicao] = ler();
    printf("%s\n", palavra);
    free(palavra);
    return 0;
}
