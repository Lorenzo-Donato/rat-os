/* Take it or leave it, for each item. */
#include <stdio.h>

int n;
int weight[12];
int value[12];

int best(int i, int room)
{
    if (i == n) return 0;
    int leave = best(i + 1, room);
    if (weight[i] > room) return leave;
    int take = value[i] + best(i + 1, room - weight[i]);
    return take > leave ? take : leave;
}

int main(void)
{
    n = ler();
    int room = ler();
    for (int i = 0; i < n; i++) {
        weight[i] = ler();
        value[i] = ler();
    }
    printf("%d\n", best(0, room));
    return 0;
}
