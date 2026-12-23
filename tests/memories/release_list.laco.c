#include <stdlib.h>
#include "lista.h"

void soltar(struct No *lista)
{
    while (lista != NULL) {
        struct No *prox = lista->prox;
        free(lista);
        lista = prox;
    }
}
