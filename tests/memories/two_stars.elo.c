#include <stdlib.h>
#include "lista.h"

void tira(No **lista, int valor)
{
    while (*lista != NULL) {
        No *no = *lista;
        if (no->valor == valor) {
            *lista = no->prox;
            free(no);
        } else {
            lista = &no->prox;
        }
    }
}
