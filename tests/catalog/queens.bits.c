/* The same with a bit for each threatened column. */
#include <stdio.h>

int place(int full, int columns, int left, int right)
{
    if (columns == full) return 1;
    int ways = 0;
    int open = full & ~(columns | left | right);
    while (open) {
        int c = open & -open;
        open ^= c;
        ways += place(full, columns | c, (left | c) << 1, (right | c) >> 1);
    }
    return ways;
}

int main(void)
{
    int n = ler();
    printf("%d\n", place((1 << n) - 1, 0, 0, 0));
    return 0;
}
