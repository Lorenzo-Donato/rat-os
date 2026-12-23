/* Tails with binary search, O(n log n). */
#include <stdio.h>

int main(void)
{
    int n = ler(), size = 0;
    int tail[24];
    for (int i = 0; i < n; i++) {
        int x = ler(), lo = 0, hi = size;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (tail[mid] < x) lo = mid + 1;
            else hi = mid;
        }
        tail[lo] = x;
        if (lo == size) size++;
    }
    printf("%d\n", size);
    return 0;
}
