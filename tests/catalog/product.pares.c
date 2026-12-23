/* Multiplies all the others, each time. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    for (int i = 0; i < n; i++) {
        int p = 1;
        for (int j = 0; j < n; j++) {
            if (j != i) p *= a[j];
        }
        printf("%d ", p);
    }
    printf("\n");
    return 0;
}
