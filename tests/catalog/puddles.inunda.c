/* Flood fill with recursion. */
#include <stdio.h>

int rows, cols;
int cell[24];

void dry(int r, int c)
{
    if (r < 0 || c < 0 || r >= rows || c >= cols) return;
    if (cell[r * cols + c] == 0) return;
    cell[r * cols + c] = 0;
    dry(r + 1, c);
    dry(r - 1, c);
    dry(r, c + 1);
    dry(r, c - 1);
}

int main(void)
{
    rows = ler();
    cols = ler();
    int puddles = 0;
    for (int i = 0; i < rows * cols; i++) cell[i] = ler();
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cell[r * cols + c] == 1) {
                puddles++;
                dry(r, c);
            }
        }
    }
    printf("%d\n", puddles);
    return 0;
}
