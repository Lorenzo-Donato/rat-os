/* Wrong: counts the same three values more than once. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int count = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            for (int k = j + 1; k < n; k++) count += v[i] + v[j] + v[k] == 0;
        }
    }
    printf("%d\n", count);
    return 0;
}
