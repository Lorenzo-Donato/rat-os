/* Swaps each zero with its neighbour. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    for (int pass = 0; pass < n; pass++) {
        for (int i = 0; i + 1 < n; i++) {
            if (a[i] == 0) {
                a[i] = a[i + 1];
                a[i + 1] = 0;
            }
        }
    }
    for (int i = 0; i < n; i++) {
        if (i > 0) printf(" ");
        printf("%d", a[i]);
    }
    return 0;
}
