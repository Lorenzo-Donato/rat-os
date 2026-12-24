#include <stdlib.h>
#include "lista.h"

void tira(No **lista, int valor)
{
    while (*lista != NULL) {
        No *no = *lista;
        if (no->valor == valor) {
            free(no);
            *lista = no->prox;
        } else {
            lista = &no->prox;
        }
    }
}
