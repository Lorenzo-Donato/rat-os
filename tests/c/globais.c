/* Globals, static variables, matrices, switch and bits. */
#include <stdio.h>

#define LADO 6

int mapa[LADO][LADO] = {
    {0, 0, 0, 1, 0, 0},
    {1, 1, 0, 1, 0, 1},
    {0, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 0},
    {0, 0, 0, 1, 0, 0},
    {1, 1, 0, 0, 0, 1},
};
static int dist[LADO][LADO];
int fila[LADO * LADO];
int *inicio = fila;
const char *nomes[] = {"norte", "leste", "sul", "oeste"};
static int total = 3 * 4 + 1;

static int proximo(void)
{
    static int n = 10;
    n += 5;
    return n;
}

static int soma(int m[][LADO], int linhas)
{
    int s = 0;
    for (int i = 0; i < linhas; i++) {
        for (int j = 0; j < LADO; j++) {
            s += m[i][j];
        }
    }
    return s;
}

/* Breadth-first search, the reason for a queue and a matrix. */
static int busca(int tx, int ty)
{
    const int dx[4] = {0, 1, 0, -1};
    const int dy[4] = {-1, 0, 1, 0};
    int head = 0;
    int tail = 0;
    for (int y = 0; y < LADO; y++) {
        for (int x = 0; x < LADO; x++) {
            dist[y][x] = -1;
        }
    }
    dist[0][0] = 0;
    fila[tail++] = 0;
    while (head < tail) {
        int at = fila[head++];
        for (int d = 0; d < 4; d++) {
            int x = at % LADO + dx[d];
            int y = at / LADO + dy[d];
            if (x < 0 || y < 0 || x >= LADO || y >= LADO || mapa[y][x] == 1 || dist[y][x] >= 0) {
                continue;
            }
            dist[y][x] = dist[at / LADO][at % LADO] + 1;
            fila[tail++] = y * LADO + x;
        }
    }
    return dist[ty][tx];
}

static const char *tipo(int n)
{
    switch (n % 4) {
    case 0:
        return "zero";
    case 1:
        n++;
    case 2:
        return n % 4 == 2 ? "dois" : "um";
    default:
        break;
    }
    return "outro";
}

int main(void)
{
    proximo();
    proximo();
    printf("%d %d\n", proximo(), total);
    printf("%d %d %d\n", busca(4, 5), busca(5, 0), soma(mapa, LADO));
    printf("%d %d %d\n", (int)sizeof mapa, (int)sizeof mapa[0], (int)sizeof mapa[0][0]);
    int *linha = mapa[3];
    printf("%d %d %d\n", linha[1], *(linha + 5), *inicio);
    for (int i = 0; i < 4; i++) {
        printf("%s %s; ", nomes[i], tipo(i));
    }
    printf("\n");
    int bits = 0x5A;
    bits |= 1 << 8;
    bits &= ~2;
    bits ^= 3;
    printf("%x %d %d %d\n", bits, bits >> 3, -8 >> 1, (bits & 8) != 0);
    int n = 0;
    for (int i = 0; i < 10; i++) {
        switch (i) {
        case 3: continue;
        case 8: break;
        default: n += i;
        }
    }
    printf("%d\n", n);
    return busca(1, 0) & 1;
}
