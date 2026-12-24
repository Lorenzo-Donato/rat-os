/* Four limits that close in. */
#include <stdio.h>

int main(void)
{
    int rows = ler(), cols = ler();
    int v[24];
    for (int i = 0; i < rows * cols; i++) v[i] = ler();
    int top = 0, bottom = rows - 1, left = 0, right = cols - 1;
    while (top <= bottom && left <= right) {
        for (int c = left; c <= right; c++) printf("%d ", v[top * cols + c]);
        top++;
        for (int r = top; r <= bottom; r++) printf("%d ", v[r * cols + right]);
        right--;
        if (top <= bottom) {
            for (int c = right; c >= left; c--) printf("%d ", v[bottom * cols + c]);
            bottom--;
        }
        if (left <= right) {
            for (int r = bottom; r >= top; r--) printf("%d ", v[r * cols + left]);
            left++;
        }
    }
    printf("\n");
    return 0;
}
