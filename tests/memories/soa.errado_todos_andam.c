#include "ratos.h"

void separa(const Rato *v, int n, Ratos *r)
{
    for (int i = 0; i < n; i++) {
        r->x[i] = v[i].x;
        r->vida[i] = v[i].vida;
    }
    r->n = n;
}

void anda(Ratos *r, int dx)
{
    for (int i = 0; i < r->n; i++) {
        if (r->vida[i] != 0) {
            r->x[i] += dx;
        }
    }
}
