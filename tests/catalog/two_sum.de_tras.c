/* Every pair, from the end: finds the last pair. */
#include <stdio.h>

int main(void)
{
    int n = ler(), target = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    for (int j = n - 1; j > 0; j--) {
        for (int i = j - 1; i >= 0; i--) {
            if (a[i] + a[j] == target) {
                printf("%d %d", i, j);
                return 0;
            }
        }
    }
    printf("-1 -1");
    return 0;
}
