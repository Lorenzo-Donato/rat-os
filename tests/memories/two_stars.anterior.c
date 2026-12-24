#include <stdlib.h>
#include "lista.h"

void tira(No **lista, int valor)
{
    No *anterior = NULL;
    No *no = *lista;
    while (no != NULL) {
        No *prox = no->prox;
        if (no->valor != valor) {
            anterior = no;
        } else {
            if (anterior == NULL) {
                *lista = prox;
            } else {
                anterior->prox = prox;
            }
            free(no);
        }
        no = prox;
    }
}
