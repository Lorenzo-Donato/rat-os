#include <string.h>

void copia(void *destino, const void *origem, int n)
{
    memcpy(destino, origem, n);
}
