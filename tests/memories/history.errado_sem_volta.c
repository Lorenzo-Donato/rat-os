static int guardados[8];
static int total = 0;

void registra(int valor)
{
    guardados[total] = valor;
    total++;
}

int lembra(int k)
{
    if (k >= 8 || k >= total) {
        return -1;
    }
    return guardados[total - 1 - k];
}
