/* XOR, then counts the bits. */
#include <stdio.h>

int main(void)
{
    int x = ler() ^ ler(), bits = 0;
    while (x) {
        bits += x & 1;
        x >>= 1;
    }
    printf("%d\n", bits);
    return 0;
}
