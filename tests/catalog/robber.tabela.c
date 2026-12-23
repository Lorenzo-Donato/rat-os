/* A table from the last house back. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    int best[26] = {0};
    for (int i = n - 1; i >= 0; i--) {
        int take = a[i] + best[i + 2];
        best[i] = take > best[i + 1] ? take : best[i + 1];
    }
    printf("%d\n", best[0]);
    return 0;
}
