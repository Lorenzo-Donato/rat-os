/* Wrong: forgets that the last badge may be the missing one. */
#include <stdio.h>

int main(void)
{
    int n = ler(), answer = 0;
    int seen[24] = {0};
    for (int i = 0; i < n; i++) seen[ler()] = 1;
    for (int i = 0; i < n; i++) {
        if (!seen[i]) answer = i;
    }
    printf("%d\n", answer);
    return 0;
}
