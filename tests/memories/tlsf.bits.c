#include "tlsf.h"

void tlsf_indice(int bytes, int *fl, int *sl)
{
    int f = 0;
    while (bytes >> (f + 1) != 0) {
        f++;
    }
    *fl = f;
    *sl = bytes >> (f - 2) & 3;
}
