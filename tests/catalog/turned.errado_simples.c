/* Wrong: the plain binary search trusts an order that is broken. */
#include <stdio.h>

int main(void)
{
    int n = ler(), target = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int lo = 0, hi = n - 1, at = -1;
    while (lo <= hi && at < 0) {
        int mid = (lo + hi) / 2;
        if (v[mid] == target) at = mid;
        else if (v[mid] < target) lo = mid + 1;
        else hi = mid - 1;
    }
    printf("%d\n", at);
    return 0;
}
