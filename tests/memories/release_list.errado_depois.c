#include <stdlib.h>
#include "lista.h"

void soltar(struct No *lista)
{
    while (lista != NULL) {
        free(lista);
        lista = lista->prox;
    }
}
