/* Wrong: a right pair, and then something else. */
#include <stdio.h>

int main(void)
{
    int n = ler(), target = ler();
    int a[24];
    int found = 0;
    for (int i = 0; i < n; i++) a[i] = ler();
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (a[i] + a[j] == target) {
                printf("%d %d\n", i, j);
                found = 1;
            }
        }
    }
    if (!found) printf("-1 -1\n");
    return 0;
}
