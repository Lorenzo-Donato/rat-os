/* struct, typedef, enum, lists in the heap. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 4
#define DOBRO (MAX * 2)

enum { BUSCA, VOLTA = 5, FOGE };
enum Cor { CLARO, ESCURO };

struct Ponto {
    int x;
    int y;
};

typedef struct {
    char nome[8];
    struct Ponto pos;
    int rota[3];
    enum Cor cor;
} Rato;

typedef struct No No;
struct No {
    int valor;
    No *prox;
};

static void anda(Rato *r, int dx)
{
    r->pos.x += dx;
    r->rota[2] = r->pos.x;
}

static No *empilha(No *topo, int valor)
{
    No *n = malloc(sizeof(No));
    n->valor = valor;
    n->prox = topo;
    return n;
}

static int distancia(const struct Ponto *a, const struct Ponto *b)
{
    return abs(a->x - b->x) + abs(a->y - b->y);
}

int main(void)
{
    Rato r = {"biu", {1, 2}, {7, 8}, ESCURO};
    Rato bando[MAX] = {{"a", {1, 1}, {0}, CLARO}, {.nome = "b", .pos = {.y = 9}}};
    struct Ponto p = {.y = 4, .x = 3};
    struct Ponto q = p;
    q.x++;
    anda(&r, 10);
    printf("%s %d %d %d %d %d\n", r.nome, r.pos.x, r.pos.y, r.rota[0], r.rota[2], r.cor);
    printf("%d %d %d %d\n", p.x, q.x, q.y, distancia(&p, &q));
    printf("%d %d %d\n", BUSCA, FOGE, DOBRO);
    bando[2] = r;
    bando[2].pos.y *= 3;
    strcpy(bando[3].nome, "dois");
    bando[3].pos = q;
    for (int i = 0; i < MAX; i++) {
        Rato *b = &bando[i];
        printf("%d:%s(%d,%d) ", i, b->nome, b->pos.x, (*b).pos.y);
    }
    printf("\n%d %d %d\n", (int)sizeof(Rato), (int)sizeof(struct Ponto), (int)(sizeof bando / sizeof bando[0]));
    Rato *fim = bando + MAX;
    int total = 0;
    for (Rato *b = bando; b < fim; b++) {
        total += b->pos.x;
    }
    printf("%d %d\n", total, (int)(fim - bando));
    No *topo = NULL;
    for (int i = 1; i <= 5; i++) {
        topo = empilha(topo, i * i);
    }
    while (topo != NULL) {
        No *vai = topo;
        printf("%d ", topo->valor);
        topo = topo->prox;
        free(vai);
    }
    printf("\n");
    return 0;
}
