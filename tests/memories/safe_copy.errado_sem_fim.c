int copiar(char *destino, int capacidade, const char *origem)
{
    int i = 0;
    while (i < capacidade - 1 && origem[i] != '\0') {
        destino[i] = origem[i];
        i++;
    }
    return origem[i] == '\0';
}
