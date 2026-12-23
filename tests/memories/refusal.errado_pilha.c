int *reservar(int n, int valor)
{
    int v[64];
    for (int i = 0; i < n && i < 64; i++) {
        v[i] = valor;
    }
    return v;
}
