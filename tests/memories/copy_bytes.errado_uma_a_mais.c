void copia(void *destino, const void *origem, int n)
{
    char *d = destino;
    const char *o = origem;
    for (int i = 0; i <= n; i++) {
        d[i] = o[i];
    }
}
