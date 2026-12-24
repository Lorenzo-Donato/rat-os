#include <stdlib.h>
#include "lanterna.h"

Lanterna *acende(int luz)
{
    Lanterna *l = malloc(sizeof(Lanterna));
    if (l != NULL) {
        l->donos = 1;
        l->luz = luz;
    }
    return l;
}

Lanterna *pega(Lanterna *l)
{
    l->donos++;
    return l;
}

int solta(Lanterna *l)
{
    if (l == NULL) {
        return 0;
    }
    int restam = --l->donos;
    if (restam == 0) {
        free(l);
    }
    return restam;
}
