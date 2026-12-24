#include <stdio.h>

int main(void)
{
    char palavra[4] = {'r', 'a', 't', 'o'};
    int posicao = ler();
    palavra[posicao] = ler();
    printf("%s\n", palavra);
    return 0;
}
