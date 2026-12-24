/* Sorts, fixes one and closes in on the other two. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    for (int i = 1; i < n; i++) {
        int x = v[i], at = i;
        while (at > 0 && v[at - 1] > x) {
            v[at] = v[at - 1];
            at--;
        }
        v[at] = x;
    }
    int count = 0;
    for (int i = 0; i < n - 2 && v[i] <= 0; i++) {
        if (i > 0 && v[i] == v[i - 1]) continue;
        int l = i + 1, r = n - 1;
        while (l < r) {
            int sum = v[i] + v[l] + v[r];
            if (sum < 0) {
                l++;
            } else if (sum > 0) {
                r--;
            } else {
                count++;
                l++;
                r--;
                while (l < r && v[l] == v[l - 1]) l++;
            }
        }
    }
    printf("%d\n", count);
    return 0;
}
