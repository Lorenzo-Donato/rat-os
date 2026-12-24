/* Counts each color. */
#include <stdio.h>

int main(void)
{
    int n = ler(), pairs = 0;
    int count[21] = {0};
    for (int i = 0; i < n; i++) count[ler()]++;
    for (int c = 1; c <= 20; c++) pairs += count[c] / 2;
    printf("%d\n", pairs);
    return 0;
}
