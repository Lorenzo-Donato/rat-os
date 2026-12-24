/* Backtracking, marking columns and diagonals. */
#include <stdio.h>

int n;
int column[8], down[16], up[16];

int place(int r)
{
    if (r == n) return 1;
    int ways = 0;
    for (int c = 0; c < n; c++) {
        if (column[c] || down[r - c + n] || up[r + c]) continue;
        column[c] = down[r - c + n] = up[r + c] = 1;
        ways += place(r + 1);
        column[c] = down[r - c + n] = up[r + c] = 0;
    }
    return ways;
}

int main(void)
{
    n = ler();
    printf("%d\n", place(0));
    return 0;
}
