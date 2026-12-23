#include <stdio.h>

int main(void)
{
    int v[22];
    int n = ler();
    for (int i = 0; i < n; i++) {
        int x = ler();
        int k = i;
        while (k > 0 && v[k - 1] > x) {
            v[k] = v[k - 1];
            k--;
        }
        v[k] = x;
    }
    printf("%d %d\n", v[(n - 1) / 2], v[n - 1]);
    return 0;
}
