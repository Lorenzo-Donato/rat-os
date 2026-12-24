/* Plays the whole game on an array. */
#include <stdio.h>

int main(void)
{
    int n = ler(), k = ler();
    int rat[20];
    for (int i = 0; i < n; i++) rat[i] = i + 1;
    int at = 0;
    while (n > 1) {
        at = (at + k - 1) % n;
        n--;
        for (int i = at; i < n; i++) rat[i] = rat[i + 1];
    }
    printf("%d\n", rat[0]);
    return 0;
}
