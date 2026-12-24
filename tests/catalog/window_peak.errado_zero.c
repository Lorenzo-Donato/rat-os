/* Wrong: starts from 0, and a window may be all negative. */
#include <stdio.h>

int main(void)
{
    int n = ler(), k = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    for (int i = 0; i + k <= n; i++) {
        int peak = 0;
        for (int j = i; j < i + k; j++) {
            if (v[j] > peak) peak = v[j];
        }
        printf("%d ", peak);
    }
    printf("\n");
    return 0;
}
