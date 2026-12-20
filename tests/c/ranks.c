#include <stdio.h>
#define SHOW(fmt, ...) printf(fmt, __VA_ARGS__)
#define OUT(...) SHOW(__VA_ARGS__)
struct Box { short a; unsigned short b; };
long add(short a, unsigned short b) { return a + b + 10L; }
int main(void)
{
    short values[4] = {-8, 6, 0, -27};
    short *p = values;
    p[1] += 3;
    struct Box b = {-7, 65535};
    unsigned long wide = 1000000UL;
    OUT("%hd %hd %hd %hd %hu\n", p[0], p[1], p[3], b.a, b.b);
    SHOW("%ld %lu\n", add(b.a, b.b), wide + 11ul);
    return 0;
}
