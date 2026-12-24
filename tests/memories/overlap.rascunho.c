void move(void *destino, const void *origem, int n)
{
    char *d = destino;
    const char *o = origem;
    char rascunho[16];
    for (int i = 0; i < n; i++) {
        rascunho[i] = o[i];
    }
    for (int i = 0; i < n; i++) {
        d[i] = rascunho[i];
    }
}
