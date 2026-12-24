/* Wrong: every two equal gloves count as a pair, and three make three. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int pairs = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) pairs += v[i] == v[j];
    }
    printf("%d\n", pairs);
    return 0;
}
