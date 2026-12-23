#include "tlsf.h"

void tlsf_indice(int bytes, int *fl, int *sl)
{
    int f = 0;
    while ((1 << f) < bytes) {
        f++;
    }
    *fl = f;
    *sl = bytes >> (f - 2) & 3;
}
