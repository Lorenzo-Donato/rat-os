/* Merge sort, counting while it merges. */
#include <stdio.h>

int v[24], w[24];

int count(int from, int to)
{
    if (to - from < 2) return 0;
    int mid = (from + to) / 2;
    int pairs = count(from, mid) + count(mid, to);
    int i = from, j = mid;
    for (int k = from; k < to; k++) {
        if (j >= to || (i < mid && v[i] <= v[j])) {
            w[k] = v[i++];
        } else {
            pairs += mid - i;
            w[k] = v[j++];
        }
    }
    for (int k = from; k < to; k++) v[k] = w[k];
    return pairs;
}

int main(void)
{
    int n = ler();
    for (int i = 0; i < n; i++) v[i] = ler();
    printf("%d\n", count(0, n));
    return 0;
}
