/* A place to write that only moves on for what stays. */
#include <stdio.h>

int main(void)
{
    int n = ler(), pos = 0;
    int v[24] = {0};
    for (int i = 0; i < n; i++) {
        int x = ler();
        if (x != 0) v[pos++] = x;
    }
    for (int i = 0; i < n; i++) printf("%d ", v[i]);
    printf("\n");
    return 0;
}
