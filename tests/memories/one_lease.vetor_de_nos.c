#include <stdio.h>
#include <stdlib.h>

struct No {
    int valor;
    struct No *prox;
};

int main(void)
{
    int n = ler();
    struct No *lista = NULL;
    struct No *nos = malloc(n * sizeof(struct No));
    if (nos == NULL) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        struct No *novo = &nos[i];
        novo->valor = ler();
        novo->prox = lista;
        lista = novo;
    }
    for (struct No *p = lista; p != NULL; p = p->prox) {
        printf("%d ", p->valor);
    }
    printf("\n");
    free(nos);
    return 0;
}
