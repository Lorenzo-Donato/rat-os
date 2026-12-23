#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int setores = ler();
    int ratos = ler();
    int *casas = malloc(setores * sizeof(int));
    if (casas == NULL) {
        return 1;
    }
    for (int i = 0; i < setores; i++) {
        casas[i] = 0;
    }
    for (int i = 0; i < ratos; i++) {
        casas[ler()]++;
    }
    for (int i = 0; i < setores; i++) {
        printf("%d ", casas[i]);
    }
    printf("\n");
    free(casas);
    return 0;
}
