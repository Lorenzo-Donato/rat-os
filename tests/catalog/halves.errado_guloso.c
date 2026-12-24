/* Wrong: each box, from the heaviest, to the lighter cart. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int left = 0, right = 0;
    for (int round = 0; round < n; round++) {
        int big = 0;
        for (int i = 1; i < n; i++) {
            if (v[i] > v[big]) big = i;
        }
        if (left <= right) left += v[big];
        else right += v[big];
        v[big] = 0;
    }
    printf("%d\n", left == right);
    return 0;
}
