#include <stdlib.h>
#include "lista.h"

void soltar(struct No *lista)
{
    free(lista);
}
