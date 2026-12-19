#include <stdio.h>

unsigned half(unsigned int x) { return x / 2u; }

int main(void)
{
    int unsigned v[2] = {0xffffffffu, 0x80000000};
    unsigned *p = v;
    printf("%u %u %u\n", half(*p), v[1] % 3, 077U);
    v[0] >>= 4;
    *p <<= 1;
    printf("%x %u %u\n", v[0], v[1] * 2, (unsigned)-1);
    unsigned n = 4294967295U;
    n /= 3;
    n %= 256;
    int neg = -1;
    printf("%u %d %u %u\n", n, neg < 1u, (neg ? neg : 0U) >> 1, ~0U);
    printf("%i %o %08X %.4x %.3u\n", neg, 077U, 0xabU, 15U, 7U);
    return 0;
}
