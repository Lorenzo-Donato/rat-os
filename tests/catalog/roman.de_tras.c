/* From the end, keeping the largest so far. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int total = 0, largest = 0;
    for (int i = n - 1; i >= 0; i--) {
        if (v[i] < largest) {
            total -= v[i];
        } else {
            total += v[i];
            largest = v[i];
        }
    }
    printf("%d\n", total);
    return 0;
}
