/* A pointer at each end. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int h[24];
    for (int i = 0; i < n; i++) h[i] = ler();
    int l = 0, r = n - 1, left = 0, right = 0, water = 0;
    while (l < r) {
        if (h[l] < h[r]) {
            if (h[l] >= left) left = h[l];
            else water += left - h[l];
            l++;
        } else {
            if (h[r] >= right) right = h[r];
            else water += right - h[r];
            r--;
        }
    }
    printf("%d\n", water);
    return 0;
}
