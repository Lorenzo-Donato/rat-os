/* Recursion that remembers. */
#include <stdio.h>

int d[9];
int known[8][8];

int cost(int i, int j)
{
    if (i == j) return 0;
    if (known[i][j] > 0) return known[i][j];
    int best = -1;
    for (int c = i; c < j; c++) {
        int total = cost(i, c) + cost(c + 1, j) + d[i] * d[c + 1] * d[j + 1];
        if (best < 0 || total < best) best = total;
    }
    known[i][j] = best;
    return best;
}

int main(void)
{
    int n = ler();
    for (int i = 0; i <= n; i++) d[i] = ler();
    printf("%d\n", cost(0, n - 1));
    return 0;
}
