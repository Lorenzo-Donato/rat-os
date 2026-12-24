/* A stack of rising heights. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int stack[24];
    int top = 0, best = 0;
    for (int i = 0; i <= n; i++) {
        int h = i < n ? v[i] : -1;
        while (top > 0 && v[stack[top - 1]] >= h) {
            int high = v[stack[--top]];
            int from = top > 0 ? stack[top - 1] + 1 : 0;
            if (high * (i - from) > best) best = high * (i - from);
        }
        if (i < n) stack[top++] = i;
    }
    printf("%d\n", best);
    return 0;
}
