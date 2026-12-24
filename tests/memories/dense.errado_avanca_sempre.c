#include "vivos.h"

int enterra(Vivos *r)
{
    int antes = r->n;
    for (int i = 0; i < r->n; i++) {
        if (r->vida[i] <= 0) {
            r->n--;
            r->numero[i] = r->numero[r->n];
            r->vida[i] = r->vida[r->n];
        }
    }
    return antes - r->n;
}
