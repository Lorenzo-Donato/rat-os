#include "vivos.h"

int enterra(Vivos *r)
{
    int vivos = 0;
    for (int i = 0; i < r->n; i++) {
        if (r->vida[i] > 0) {
            r->numero[vivos] = r->numero[i];
            r->vida[vivos] = r->vida[i];
            vivos++;
        }
    }
    int fora = r->n - vivos;
    r->n = vivos;
    return fora;
}
