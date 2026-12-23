#include <string.h>

int copiar(char *destino, int capacidade, const char *origem)
{
    strcpy(destino, origem);
    return 1;
}
