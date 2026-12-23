/* Breadth first: every amount reachable with 1 coin, then 2... */
#include <stdio.h>

int main(void)
{
    int n = ler(), amount = ler();
    int coin[16], dist[64], queue[64];
    int head = 0, tail = 0;
    for (int i = 0; i < n; i++) coin[i] = ler();
    for (int i = 0; i < 64; i++) dist[i] = -1;
    dist[0] = 0;
    queue[tail++] = 0;
    while (head < tail) {
        int at = queue[head++];
        for (int i = 0; i < n; i++) {
            int to = at + coin[i];
            if (to <= amount && dist[to] < 0) {
                dist[to] = dist[at] + 1;
                queue[tail++] = to;
            }
        }
    }
    printf("%d\n", dist[amount]);
    return 0;
}
