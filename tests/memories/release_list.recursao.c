#include <stdlib.h>
#include "lista.h"

void soltar(struct No *lista)
{
    if (lista == NULL) {
        return;
    }
    soltar(lista->prox);
    free(lista);
}
