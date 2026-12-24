/* Sorts both words and compares them. */
#include <stdio.h>

void sort(int *v, int n)
{
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (v[j] < v[i]) {
                int t = v[i];
                v[i] = v[j];
                v[j] = t;
            }
        }
    }
}

int main(void)
{
    int n = ler();
    int a[12], b[12];
    for (int i = 0; i < n; i++) a[i] = ler();
    for (int i = 0; i < n; i++) b[i] = ler();
    sort(a, n);
    sort(b, n);
    int same = 1;
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) same = 0;
    }
    printf("%d\n", same);
    return 0;
}
