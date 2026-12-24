void move(void *destino, const void *origem, int n)
{
    char *d = destino;
    const char *o = origem;
    if (n < 0) {
        for (int i = 0; i < n; i++) {
            d[i] = o[i];
        }
    } else {
        for (int i = n - 1; i >= 0; i--) {
            d[i] = o[i];
        }
    }
}
