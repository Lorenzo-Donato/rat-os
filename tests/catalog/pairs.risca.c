/* Looks for a partner and crosses both out. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int pairs = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n && v[i] > 0; j++) {
            if (v[j] == v[i]) {
                v[i] = 0;
                v[j] = 0;
                pairs++;
            }
        }
    }
    printf("%d\n", pairs);
    return 0;
}
