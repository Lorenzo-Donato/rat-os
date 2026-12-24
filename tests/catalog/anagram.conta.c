/* Counts letters. */
#include <stdio.h>

int main(void)
{
    int n = ler(), same = 1;
    int count[27] = {0};
    for (int i = 0; i < n; i++) count[ler()]++;
    for (int i = 0; i < n; i++) {
        if (--count[ler()] < 0) same = 0;
    }
    printf("%d\n", same);
    return 0;
}
