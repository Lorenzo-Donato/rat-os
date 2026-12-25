#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* sizeof, strlen and offsetof are a size_t, which has no sign, and sizeof
 * takes any expression without running it. Nothing here depends on the
 * size of a pointer or of a long. */
struct Rato {
    char nome[6];
    int peso;
    short patas[4];
};

int nunca(void); /* no definition: sizeof does not call it */
extern int longe[3];

static int conta;
static int soma(void) { return ++conta; }

int main(void)
{
    /* a comparison or a sum with an int loses the sign */
    int menos = -1;
    printf("%d %d %d\n", sizeof(int) > -1, sizeof(int) - 5 < 0, menos < sizeof(char));
    printf("%d %d %d\n", strlen("abc") > -1, strlen("abc") - 4 < 0, strlen("") - 1 > 100);
    printf("%d %d\n", offsetof(struct Rato, peso) > -1, _Alignof(int) > menos);
    printf("%d %d\n", (int)sizeof(int) > -1, (int)strlen("abc") - 4 < 0);
    printf("%d %d\n", (int)(sizeof(int) - 5), (sizeof(int) - 5) / 2 > 1000);
    printf("%zu %zu %3zu|%-3zu|\n", sizeof(int), strlen("queijo"), sizeof(char), sizeof(short));

    /* any expression between the parentheses */
    char c = 1;
    short h = 2;
    printf("%d %d %d\n", (int)sizeof(1 + 2), (int)sizeof(1 << 3), (int)sizeof(3.0f + 1));
    printf("%d %d %d\n", (int)sizeof(1 ? (char)1 : (char)2), (int)sizeof(c + c), (int)sizeof(-h));
    printf("%d %d %d %d\n", (int)sizeof(3.0f + 1.0), (int)sizeof(1 < 2), (int)sizeof(1 && c), (int)sizeof((1 + 2)));
    printf("%d %d %d\n", (int)sizeof(c), (int)sizeof(c = 5), (int)sizeof(c += 5));
    printf("%d %d %d %d\n", (int)sizeof c + 1, (int)sizeof(c) + 1, (int)sizeof(int) * 2, (int)sizeof (c) * 2);

    /* what comes after the ')' belongs to the operand */
    int m[3][5];
    struct Rato r, *p = &r;
    printf("%d %d %d\n", (int)sizeof(m), (int)sizeof(m)[0], (int)sizeof(m)[0][0]);
    printf("%d %d %d\n", (int)sizeof(*p), (int)sizeof(p)->nome, (int)sizeof(r).patas);
    printf("%d %d\n", (int)sizeof(m + 1) == (int)sizeof(int *), (int)(sizeof(m) / sizeof(m[0])));
    printf("%d %d %d\n", (int)sizeof(int[4]), (int)sizeof(short[2][3]), (int)sizeof(struct Rato[2]));
    printf("%d %d\n", (int)sizeof("rato"), (int)sizeof(int (*)(int)) == (int)sizeof(void *));

    /* the operand never runs */
    int x = 1;
    printf("%d %d %d\n", (int)sizeof(x++), (int)sizeof(soma()), (int)sizeof(1 / 0));
    printf("%d %d %d %d\n", x, conta, (int)sizeof(nunca() + 1), (int)sizeof(longe));
    return soma();
}
