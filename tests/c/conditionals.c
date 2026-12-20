#include <stdio.h>

#define LEVEL 2
#define FEATURE

int main(void)
{
    int n = 0;
#if LEVEL > 1
    n += 1;
#elif LEVEL == 1
    n += 10;
#else
    n += 100;
#endif
#if defined(FEATURE) && !defined(OTHER)
    n += 2;
#endif
#if 0
    this is not C
#elif (2 + 3) * 4 == 20
    n += 4;
#endif
    printf("%d\n", n);
    return 0;
}
