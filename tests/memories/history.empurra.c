static int guardados[8] = {-1, -1, -1, -1, -1, -1, -1, -1};

void registra(int valor)
{
    for (int i = 7; i > 0; i--) {
        guardados[i] = guardados[i - 1];
    }
    guardados[0] = valor;
}

int lembra(int k)
{
    return k < 8 ? guardados[k] : -1;
}
