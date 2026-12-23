#include <stdio.h>
#include <stdlib.h>

struct No {
    int valor;
    struct No *prox;
};

int main(void)
{
    struct No *topo = NULL;
    int n = 0;
    for (int x = ler(); x != 0; x = ler()) {
        struct No *novo = malloc(sizeof(struct No));
        if (novo == NULL) {
            return 1;
        }
        novo->valor = x;
        novo->prox = topo;
        topo = novo;
        n++;
    }
    printf("%d", n);
    while (topo != NULL) {
        struct No *prox = topo->prox;
        printf(" %d", topo->valor);
        free(topo);
        topo = prox;
    }
    printf("\n");
    return 0;
}
