/* A window that jumps past the last time each code was seen. */
#include <stdio.h>

int main(void)
{
    int n = ler(), start = 0, best = 0;
    int last[27];
    for (int c = 0; c < 27; c++) last[c] = -1;
    for (int i = 0; i < n; i++) {
        int c = ler();
        if (last[c] >= start) start = last[c] + 1;
        last[c] = i;
        if (i - start + 1 > best) best = i - start + 1;
    }
    printf("%d\n", best);
    return 0;
}
