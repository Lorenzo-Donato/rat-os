/* Pivot, swap, reverse. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int i = n - 2;
    while (i >= 0 && v[i] >= v[i + 1]) i--;
    if (i >= 0) {
        int j = n - 1;
        while (v[j] <= v[i]) j--;
        int t = v[i];
        v[i] = v[j];
        v[j] = t;
    }
    for (int l = i + 1, r = n - 1; l < r; l++, r--) {
        int t = v[l];
        v[l] = v[r];
        v[r] = t;
    }
    for (int k = 0; k < n; k++) printf("%d ", v[k]);
    printf("\n");
    return 0;
}
