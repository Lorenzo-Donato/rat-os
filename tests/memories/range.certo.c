const int *procura(const int *inicio, const int *fim, int alvo)
{
    while (inicio != fim && *inicio != alvo) {
        inicio++;
    }
    return inicio;
}
