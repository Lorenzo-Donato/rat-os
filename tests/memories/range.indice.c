const int *procura(const int *inicio, const int *fim, int alvo)
{
    int n = fim - inicio;
    for (int i = 0; i < n; i++) {
        if (inicio[i] == alvo) {
            return &inicio[i];
        }
    }
    return fim;
}
