#include <stdio.h>
#include <string.h>

/* The ways C17 has to fill arrays, structs and unions. */
struct Ponto { int x, y; };
struct Rato { char nome[4]; struct Ponto pos; int itens[3]; };
union Dado { int inteiro; char letras[4]; };
enum { NORTE, SUL, LESTE, OESTE };

static int faixa[6] = {[4] = 9, 8, [1] = 7};
static int grade[2][3] = {1, 2, 3, 4};
static struct Rato turma[3] = {[1] = {"Bia", {1, 2}, {3}}, {.pos.y = 5, 6}};
static const char *rumo[] = {[OESTE] = "oeste", [NORTE] = "norte"};
static char sigla[3] = "abc";

static int calls;
static int call(int n) { calls++; return n; }

static void show(const char *what, const int *v, int n)
{
    printf("%s:", what);
    for (int i = 0; i < n; i++) printf(" %d", v[i]);
    printf("\n");
}

static void rat(const struct Rato *r)
{
    printf("[%d %d %d %d] (%d, %d)", r->nome[0], r->nome[1], r->nome[2], r->nome[3], r->pos.x, r->pos.y);
    show("", r->itens, 3);
}

int main(void)
{
    /* designators, and what comes after them */
    int a[4] = {[2] = 3, 4};
    int b[] = {[3] = 1, [0] = 5, 6};
    int over[3] = {1, 2, 3 + 0, [0] = 7, 8};
    show("a", a, 4);
    show("b", b, (int)(sizeof b / sizeof b[0]));
    show("over", over, 3);
    show("faixa", faixa, 6);
    printf("%s %d %d %s\n", rumo[0], rumo[1] == NULL, rumo[2] == NULL, rumo[3]);

    /* a matrix without the braces of its rows */
    int m[2][2] = {1, 2, 3, 4};
    int part[3][2] = {{1}, 2, 3, {4, 5}};
    int open[][3] = {1, 2, 3, 4, 5};
    int at[3][3] = {[1][1] = 5, 6, 7, [0] = {1, [2] = 2}};
    show("m", m[0], 2);
    show("m", m[1], 2);
    for (int i = 0; i < 3; i++) show("part", part[i], 2);
    printf("%d\n", (int)(sizeof open / sizeof open[0]));
    show("open", open[1], 3);
    for (int i = 0; i < 3; i++) show("at", at[i], 3);
    show("grade", grade[1], 3);

    /* a text with no room for its \0 is not a text */
    char s[3] = "abc";
    char t[2][3] = {"ab", "cde"};
    char u[] = {"rato"};
    char w[8] = {"oi"};
    printf("%c%c%c %d %c%c%c %.3s\n", s[0], s[1], s[2], (int)sizeof s, t[1][0], t[1][1], t[1][2], sigla);
    printf("%s %d %s %d %d\n", u, (int)sizeof u, w, (int)strlen(w), w[7]);

    /* structs in a row, whole ones among them, and unions */
    struct Ponto q = {8, 9};
    struct Ponto pts[4] = {1, 2, q, {.y = 3}, 4};
    for (int i = 0; i < 4; i++) printf("(%d, %d) ", pts[i].x, pts[i].y);
    struct Rato flat[2] = {"Ana", 1, 2, 3, 4, 5, "Leo", 6};
    struct Rato deep = {.itens[1] = 4, 5, .pos.x = 6, 7, 8, .nome[1] = 'z'};
    printf("\n");
    rat(&flat[0]); rat(&flat[1]); rat(&deep);
    for (int i = 0; i < 3; i++) rat(&turma[i]);
    union Dado d[3] = {1, 2, {.letras = {1, 1}}};
    printf("%d %d %d\n", d[0].inteiro, d[1].inteiro, d[2].inteiro);

    /* the last value of a place wins, and a new list starts it again */
    int two[2][2] = {{1, 2}, {3, 4}, [0] = {5}};
    char again[4] = {[0] = 'x', [3] = 'y'};
    struct Ponto z = {.x = call(1), .y = call(2)};
    int one = {3}, braced[2] = {{4}, {5}, };
    show("two", two[0], 2);
    printf("%d %d %d %d %d %d\n", again[0], again[1], again[3], z.x, z.y, calls);
    printf("%d %d %d\n", one, braced[0], braced[1]);
    return a[3];
}
