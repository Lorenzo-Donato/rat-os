/* Each swap of a bubble sort undoes one. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int pairs = 0;
    for (int end = n - 1; end > 0; end--) {
        for (int i = 0; i < end; i++) {
            if (v[i] > v[i + 1]) {
                int t = v[i];
                v[i] = v[i + 1];
                v[i + 1] = t;
                pairs++;
            }
        }
    }
    printf("%d\n", pairs);
    return 0;
}
