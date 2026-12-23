#include "tlsf.h"

void tlsf_indice(int bytes, int *fl, int *sl)
{
    int potencia = 1;
    *fl = 0;
    while (potencia * 2 <= bytes) {
        potencia *= 2;
        *fl += 1;
    }
    *sl = (bytes - potencia) / (potencia / 4);
}
