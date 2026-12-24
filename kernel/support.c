/* @pt O compilador pode trocar um laço seu por uma chamada a estas funções, */
/* @pt mesmo sem biblioteca. Num kernel, quem as escreve é você. */
/* @en The compiler may turn a loop of yours into a call to these functions, */
/* @en even without a library. In a kernel, you are the one who writes them. */
#include <stddef.h>

/* @pt Se você escrever a sua strlen, por exemplo, é ela que vale. */
/* @en If you write a strlen of your own, for example, yours is the one used. */
#define WEAK __attribute__((weak))

WEAK void *memcpy(void *to, const void *from, size_t n)
{
    unsigned char *d = to;
    const unsigned char *s = from;
    while (n-- > 0) {
        *d++ = *s++;
    }
    return to;
}

WEAK void *memmove(void *to, const void *from, size_t n)
{
    unsigned char *d = to;
    const unsigned char *s = from;
    if (d <= s) {
        return memcpy(to, from, n);
    }
    while (n-- > 0) {
        d[n] = s[n];
    }
    return to;
}

WEAK void *memset(void *to, int value, size_t n)
{
    unsigned char *d = to;
    while (n-- > 0) {
        *d++ = (unsigned char)value;
    }
    return to;
}

WEAK int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a;
    const unsigned char *y = b;
    for (; n > 0; n--, x++, y++) {
        if (*x != *y) {
            return *x - *y;
        }
    }
    return 0;
}

WEAK size_t strlen(const char *s)
{
    size_t n = 0;
    while (s[n] != 0) {
        n++;
    }
    return n;
}
