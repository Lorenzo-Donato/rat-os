void copia(void *destino, const void *origem, int n)
{
    char *d = destino;
    const char *o = origem;
    for (int i = 0; i < n && o[i] != 0; i++) {
        d[i] = o[i];
    }
}
