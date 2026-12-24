const int *procura(const int *inicio, const int *fim, int alvo)
{
    while (*inicio != alvo && inicio != fim) {
        inicio++;
    }
    return inicio;
}
