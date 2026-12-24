/* Wrong: only looks at neighbors. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int pairs = 0;
    for (int i = 0; i + 1 < n; i++) pairs += v[i] > v[i + 1];
    printf("%d\n", pairs);
    return 0;
}
