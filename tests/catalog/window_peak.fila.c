/* A queue of indices with falling readings. */
#include <stdio.h>

int main(void)
{
    int n = ler(), k = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int queue[24];
    int front = 0, back = 0;
    for (int i = 0; i < n; i++) {
        while (back > front && v[queue[back - 1]] <= v[i]) back--;
        queue[back++] = i;
        if (queue[front] <= i - k) front++;
        if (i >= k - 1) printf("%d ", v[queue[front]]);
    }
    printf("\n");
    return 0;
}
