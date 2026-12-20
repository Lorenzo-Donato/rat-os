#include <stdio.h>
#define COUNT 3U
#define TWICE(n) ((n) + (n))
#define MAXIMUM(a, b) ((a) > (b) ? (a) : (b))
#define BIT(i) (1U << (i))
#define LAST() (COUNT - 1U)
#define SHOW(s, x) printf("%s %u\n", (s), (x))
#define ADD(a,b) ((a) + /* gap */ (b))
#define STR(x) #x
#define CAT(a, b) a##b
#define GLUE(a, b, c) a##b##c

unsigned sum(unsigned a, unsigned b) { return a + b; }
int main(void)
{
    unsigned values[COUNT] = {1, 2, 3};
    SHOW("x, (s)", TWICE(TWICE(values[LAST()])));
    SHOW("flag", MAXIMUM(BIT(31), sum(1U, 2U)));
    SHOW("comma", ADD(',',
                      1U));
    printf("%s %d %d\n", STR(1 + 2), CAT(7, 8), GLUE(1, 2, 3));
    return 0;
}
