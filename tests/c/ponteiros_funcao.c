#include <stdio.h>
#include <stdlib.h>

/* Tables, fields, typedefs, parameters and returns: a pointer to a
 * function is a value like any other. */
typedef struct Rat Rat;
typedef void (*Act)(Rat *);
typedef int (*Compare)(const void *, const void *);
typedef struct { const char *name; void (*greet)(const Rat *); Act act; } Kind;
struct Rat { const Kind *kind; int energy; int (*mood)(int); };

static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
static int mul(int a, int b) { return a * b; }
static int (*const ops[])(int, int) = {add, sub, mul, NULL};

static void squeak(const Rat *r) { printf("%s %d\n", r->kind->name, r->energy); }
static void dig(Rat *r) { r->energy -= 3; }
static void rest(Rat *r) { r->energy += 2; }
static const Kind digger = {"digger", squeak, dig};
static const Kind sleeper = {.act = rest, .name = "sleeper", .greet = &squeak};

static int calm(int x) { return x; }
static int angry(int x) { return -x; }

static Act pick(int n) { return n > 0 ? dig : rest; }
static int up(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static int down(const void *a, const void *b) { return up(b, a); }

static void sort(void *base, int n, int size, Compare cmp)
{
    char *v = base;
    for (int i = 1; i < n; i++) {
        for (int j = i; j > 0 && cmp(v + (j - 1) * size, v + j * size) > 0; j--) {
            for (int k = 0; k < size; k++) {
                char t = v[j * size + k];
                v[j * size + k] = v[(j - 1) * size + k];
                v[(j - 1) * size + k] = t;
            }
        }
    }
}

static int apply(int (*const table[])(int, int), int which, int a, int b) { return (*table[which])(a, b); }
static int twice(int (*f)(int), int x) { return f(f(x)); }
static void each(const int *v, int n, void (*visit)(void *ctx, int value), void *ctx)
{
    for (int i = 0; i < n; i++) visit(ctx, v[i]);
}
static void total(void *ctx, int value) { *(int *)ctx += value; }

int main(void)
{
    for (int i = 0; ops[i] != NULL; i++) printf("%d ", ops[i](7, 3));
    printf("%d %d\n", apply(ops, 1, 9, 4), (int)(sizeof ops / sizeof ops[0]));

    Rat rats[2] = {{&digger, 10, calm}, {&sleeper, 5, angry}};
    for (int i = 0; i < 2; i++) {
        Rat *r = &rats[i];
        r->kind->act(r);
        (*r->kind->greet)(r);
        printf("%d\n", r->mood(r->energy));
    }
    rats[0].mood = rats[1].mood;
    printf("%d %d\n", twice(rats[0].mood, 4), rats[0].mood == angry);

    Act act = pick(0);
    act(&rats[0]);
    pick(1)(&rats[1]);
    printf("%d %d\n", rats[0].energy, rats[1].energy);

    int v[5] = {4, 1, 5, 2, 3};
    sort(v, 5, sizeof v[0], up);
    printf("%d %d ", v[0], v[4]);
    sort(v, 5, sizeof v[0], down);
    printf("%d %d\n", v[0], v[4]);

    int sum = 0;
    each(v, 5, total, &sum);
    int (*unset)(int) = NULL;
    static Act memory[2];
    if (!unset && memory[1] == NULL) printf("%d\n", sum);

    Act *heap = calloc(2, sizeof(Act));
    heap[1] = dig;
    if (heap[0] == NULL && heap[1]) heap[1](&rats[0]);
    printf("%d\n", rats[0].energy);
    free(heap);
    return 0;
}
