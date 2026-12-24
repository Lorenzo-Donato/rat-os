/* Sorts by start and stretches the current shift. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int start[12], end[12];
    for (int i = 0; i < n; i++) {
        int s = ler(), e = ler(), at = i;
        while (at > 0 && start[at - 1] > s) {
            start[at] = start[at - 1];
            end[at] = end[at - 1];
            at--;
        }
        start[at] = s;
        end[at] = e;
    }
    int s = start[0], e = end[0];
    for (int i = 1; i < n; i++) {
        if (start[i] <= e) {
            if (end[i] > e) e = end[i];
        } else {
            printf("%d %d ", s, e);
            s = start[i];
            e = end[i];
        }
    }
    printf("%d %d\n", s, e);
    return 0;
}
