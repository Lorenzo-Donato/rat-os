/* Boyer and Moore: a candidate and a balance. */
#include <stdio.h>

int main(void)
{
    int n = ler(), candidate = 0, balance = 0;
    for (int i = 0; i < n; i++) {
        int vote = ler();
        if (balance == 0) candidate = vote;
        balance += vote == candidate ? 1 : -1;
    }
    printf("%d\n", candidate);
    return 0;
}
