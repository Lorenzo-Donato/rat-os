/* Wrong: counts cells with no water above nor to the left. */
#include <stdio.h>

int main(void)
{
    int rows = ler(), cols = ler(), puddles = 0;
    int cell[24];
    for (int i = 0; i < rows * cols; i++) cell[i] = ler();
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cell[r * cols + c] == 0) continue;
            if (r > 0 && cell[(r - 1) * cols + c] == 1) continue;
            if (c > 0 && cell[r * cols + c - 1] == 1) continue;
            puddles++;
        }
    }
    printf("%d\n", puddles);
    return 0;
}
