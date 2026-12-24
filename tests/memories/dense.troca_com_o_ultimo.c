#include "vivos.h"

int enterra(Vivos *r)
{
    int antes = r->n;
    int i = 0;
    while (i < r->n) {
        if (r->vida[i] > 0) {
            i++;
        } else {
            r->n--;
            r->numero[i] = r->numero[r->n];
            r->vida[i] = r->vida[r->n];
        }
    }
    return antes - r->n;
}
