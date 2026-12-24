/* Compacts the array in place. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int kept = 1;
    for (int i = 1; i < n; i++) {
        if (v[i] != v[kept - 1]) v[kept++] = v[i];
    }
    for (int i = 0; i < kept; i++) printf("%d ", v[i]);
    printf("\n");
    return 0;
}
