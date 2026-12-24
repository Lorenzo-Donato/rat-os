#include <stdio.h>

int main(void)
{
    char palavra[] = "rato";
    int posicao = ler();
    palavra[posicao] = ler();
    printf("%s\n", palavra);
    return 0;
}
