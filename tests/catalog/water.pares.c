/* Every pair of bars. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    int best = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            int low = a[i] < a[j] ? a[i] : a[j];
            if (low * (j - i) > best) best = low * (j - i);
        }
    }
    printf("%d\n", best);
    return 0;
}
