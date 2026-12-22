#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* Act 7: data structures. Each mission has a piece missing from one, and
 * a job for which it is the short way. Any other way that gives the right
 * answer passes too; it only takes more steps. */

/* --- strings ------------------------------------------------------------------ */

/* Two names, letter by letter: the length, then each letter. */
static void apelido_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {2, 'a', 'b', 2, 'a', 'c'}},           /* the last letter decides */
        {6, {2, 'b', 'b', 2, 'b', 'a'}},
        {7, {2, 'r', 'a', 3, 'r', 'a', 't'}},      /* one is the start of the other */
        {8, {3, 'r', 'a', 't', 3, 'r', 'a', 't'}}, /* the same name */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    char first[9];
    int n = case_pick(rng, 1, 8);
    n = n < 1 ? 1 : n > 8 ? 8 : n; /* the helper's range, said out loud for the analyzer */
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        first[k] = (char)case_pick(rng, 'a', 'd');
        case_add(in, first[k]);
    }
    int m = case_pick(rng, 0, 5) == 0 ? n : case_pick(rng, 1, 8);
    m = m < 1 ? 1 : m > 8 ? 8 : m;
    case_add(in, m);
    for (int k = 0; k < m; k++) {
        int c = k < n && case_pick(rng, 0, 2) > 0 ? first[k] : case_pick(rng, 'a', 'd');
        case_add(in, c);
    }
}

/* Reads the two names and says who comes first: 1, 2, or 0 for equal. */
static void apelido_expect(const MissionInput *in, char *out, size_t size)
{
    /* Validate both counted strings before indexing or copying either. */
    enum { MAX_NAME = 8 };
    char a[MAX_NAME + 1] = {0}, b[MAX_NAME + 1] = {0};
    if (!size) return;
    out[0] = 0;
    if (in->count < 2 || in->count > MISSION_INPUTS) return;
    int n = in->v[0];
    if (n < 0 || n > MAX_NAME || n + 2 > in->count) return;
    int m = in->v[n + 1];
    if (m < 0 || m > MAX_NAME || n + m + 2 != in->count) return;
    for (int i = 0; i < n; i++) a[i] = (char)in->v[i + 1];
    for (int i = 0; i < m; i++) b[i] = (char)in->v[n + 2 + i];
    int order = strcmp(a, b);
    snprintf(out, size, "%d\n", order < 0 ? 1 : order > 0 ? 2 : 0);
}

/* --- structs ------------------------------------------------------------------ */

/* A rat's record: life, hunger, and the doses it takes. */
static void ficha_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {30, 5, 1, 10}},
        {5, {20, 0, 2, 5, 7}},
        {4, {10, 1, 1, 4}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    case_add(in, case_pick(rng, 10, 50));
    case_add(in, case_pick(rng, 0, 5));
    int n = case_pick(rng, 1, 4);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 1, 15));
    }
}

static void ficha_expect(const MissionInput *in, char *out, size_t size)
{
    int vida = in->v[0];
    int fome = in->v[1];
    int n = in->v[2];
    for (int i = 0; i < n && 3 + i < in->count; i++) {
        vida += in->v[3 + i];
        if (fome > 0) {
            fome--;
        }
    }
    snprintf(out, size, "Vida: %d Fome: %d\n", vida, fome);
}

/* --- a network ---------------------------------------------------------------- */

/* Rooms and the corridors between them: the matrix says who talks to whom. */
static void rede_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {2, 0, 1, 1, 0}}, /* two rooms, both ways */
        {5, {2, 0, 0, 0, 0}}, /* one room alone */
        {5, {2, 0, 1, 0, 0}}, /* one way only */
        {2, {1, 0}},         /* a single room */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 1, 4);
    case_add(in, n);
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            case_add(in, r != c && case_pick(rng, 0, 2) > 0 ? 1 : 0);
        }
    }
}

/* The rooms reachable from 0, counted once each. */
static void rede_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    if (n < 1 || n > 4 || in->count != 1 + n * n) {
        if (size) out[0] = 0;
        return;
    }
    int seen[6] = {0};
    int pilha[6];
    int fim = 0;
    pilha[fim++] = 0;
    seen[0] = 1;
    int salas = 0;
    while (fim > 0) {
        int r = pilha[--fim];
        salas++;
        for (int j = 0; j < n; j++) {
            if (in->v[1 + r * n + j] == 1 && !seen[j] && fim < 6) {
                seen[j] = 1;
                pilha[fim++] = j;
            }
        }
    }
    snprintf(out, size, "Salas: %d\n", salas);
}

/* --- a stack ------------------------------------------------------------------ */

/* Opens and closes valves in order, with a mistake now and then. */
static void pilha_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 1, 2, -2, -1}}, {4, {3, 1, 2, -1}}, {2, {1, -1}}, {4, {3, 5, -5, -5}}, {3, {2, 4, 6}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    int open[MISSION_INPUTS];
    int depth = 0;
    const int n = case_pick(rng, 1, 20);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        if (depth > 0 && case_pick(rng, 0, 2) > 0) {
            bool slip = case_pick(rng, 0, 9) == 0;
            case_add(in, slip ? -case_pick(rng, 1, 9) : -open[depth - 1]);
            depth--;
        } else {
            if (depth < MISSION_INPUTS) {
                open[depth] = case_pick(rng, 1, 9);
                case_add(in, open[depth]);
                depth++;
            }
        }
    }
}

static void pilha_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t open[MISSION_INPUTS];
    int depth = 0;
    int wrong = 0;
    for (int i = 1; i < in->count && wrong == 0; i++) {
        if (in->v[i] > 0) {
            open[depth++] = in->v[i];
        } else if (depth == 0 || open[depth - 1] != -in->v[i]) {
            wrong = i;
        } else {
            depth--;
        }
    }
    snprintf(out, size, "Erro: %d\n", wrong);
}

/* --- a queue ------------------------------------------------------------------ */

static void fila_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 2, 1, 3}}, {2, {1, 4}}, {5, {4, 1, 1, 1, 1}}, {4, {3, 3, 3, 1}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 8), 1, 5);
    }
}

/* Whoever wants less leaves first; between equals, whoever came first. */
static void fila_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t gone[MISSION_INPUTS];
    int n = 0;
    for (int round = 1; round <= 5; round++) {
        for (int i = 1; i < in->count; i++) {
            if (in->v[i] == round) {
                gone[n++] = i;
            }
        }
    }
    case_print(gone, n, out, size);
}

/* --- a hash table ------------------------------------------------------------- */

static const VmFile tabela_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int repetida(int *v, int n);\n"
                "int main(void) {\n"
                "    int v[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    printf(\"Repetida: %d\\n\", repetida(v, n));\n"
                "    return 0;\n"
                "}\n"},
};

static void tabela_make(int i, uint32_t *rng, MissionInput *in)
{
    /* 1 and 65 live in the same drawer of 64 */
    static const Fixed cases[] = {{5, {4, 70, 12, 33, 70}}, {4, {3, 65, 1, 129}}, {4, {3, 65, 1, 65}}, {3, {2, 8, 8}}, {2, {1, 5}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    case_list(in, rng, case_pick(rng, 2, 20), 1, 9999);
    if (case_pick(rng, 0, 3) > 0) {
        int last = case_pick(rng, 2, in->count - 1);
        in->v[last] = in->v[case_pick(rng, 1, last - 1)];
    }
}

static void tabela_expect(const MissionInput *in, char *out, size_t size)
{
    int again = -1;
    for (int i = 2; i < in->count && again < 0; i++) {
        for (int k = 1; k < i; k++) {
            again = in->v[k] == in->v[i] ? in->v[i] : again;
        }
    }
    snprintf(out, size, "Repetida: %d\n", again);
}

/* --- a linked list ------------------------------------------------------------ */

static const VmFile lista_files[] = {
    {"cano.h", "#ifndef CANO_H\n"
               "#define CANO_H\n"
               "struct Cano {\n"
               "    int metros;\n"
               "    struct Cano *proximo;\n"
               "};\n"
               "struct Cano *insere(struct Cano *inicio, int metros);\n"
               "#endif\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"cano.h\"\n"
                "int main(void) {\n"
                "    struct Cano *inicio = NULL;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { inicio = insere(inicio, ler()); }\n"
                "    for (struct Cano *c = inicio; c != NULL; c = c->proximo) {\n"
                "        printf(\"%d \", c->metros);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    while (inicio != NULL) {\n"
                "        struct Cano *proximo = inicio->proximo;\n"
                "        free(inicio);\n"
                "        inicio = proximo;\n"
                "    }\n"
                "    return 0;\n"
                "}\n"},
};

static void lista_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 4, 9, 6}}, {2, {1, 7}}, {4, {3, 5, 2, 5}}, {4, {3, 1, 2, 3}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 14), 1, 50);
    }
}

static void sorted(const MissionInput *in, int sign, int32_t *v)
{
    const int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        int k = i;
        while (k > 0 && v[k - 1] * sign > in->v[i + 1] * sign) {
            v[k] = v[k - 1];
            k--;
        }
        v[k] = in->v[i + 1];
    }
}

static void lista_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    sorted(in, 1, v);
    case_print(v, in->count - 1, out, size);
}

/* --- a tree ------------------------------------------------------------------- */

static const VmFile arvore_files[] = {
    {"tunel.h", "#ifndef TUNEL_H\n"
                "#define TUNEL_H\n"
                "struct Tunel {\n"
                "    int numero;\n"
                "    struct Tunel *esq;   // os de número menor\n"
                "    struct Tunel *dir;   // os de número maior\n"
                "};\n"
                "int altura(struct Tunel *raiz);\n"
                "#endif\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"tunel.h\"\n"
                "struct Tunel tuneis[24];\n"
                "int main(void) {\n"
                "    struct Tunel *raiz = NULL;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        struct Tunel **lugar = &raiz;\n"
                "        tuneis[i].numero = ler();\n"
                "        while (*lugar != NULL) {\n"
                "            struct Tunel *aqui = *lugar;\n"
                "            if (tuneis[i].numero < aqui->numero) { lugar = &aqui->esq; }\n"
                "            else { lugar = &aqui->dir; }\n"
                "        }\n"
                "        *lugar = &tuneis[i];\n"
                "    }\n"
                "    printf(\"Altura: %d\\n\", altura(raiz));\n"
                "    return 0;\n"
                "}\n"},
};

static void arvore_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 5, 2, 8}}, {1, {0}}, {2, {1, 4}}, {4, {3, 1, 2, 3}}, {5, {4, 9, 4, 6, 5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 16), 1, 99);
    }
}

static void arvore_expect(const MissionInput *in, char *out, size_t size)
{
    int level[MISSION_INPUTS] = {0};
    int deepest = 0;
    for (int i = 1; i < in->count; i++) { /* below the deeper of its two neighbours in order */
        int low = 0;
        int high = 0;
        for (int k = 1; k < i; k++) {
            if (in->v[k] <= in->v[i]) {
                low = low == 0 || in->v[k] >= in->v[low] ? k : low;
            } else {
                high = high == 0 || in->v[k] < in->v[high] ? k : high;
            }
        }
        level[i] = 1 + (level[low] > level[high] ? level[low] : level[high]);
        deepest = level[i] > deepest ? level[i] : deepest;
    }
    snprintf(out, size, "Altura: %d\n", deepest);
}

/* --- a heap ------------------------------------------------------------------- */

static const VmFile triagem_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void poe(int *h, int *n, int x);\n"
                "// Tira o maior: o último sobe para o topo e desce até o lugar dele.\n"
                "int tira(int *h, int *n) {\n"
                "    int maior = h[0];\n"
                "    int x = h[--*n];\n"
                "    int i = 0;\n"
                "    while (2 * i + 1 < *n) {\n"
                "        int f = 2 * i + 1;\n"
                "        if (f + 1 < *n && h[f + 1] > h[f]) { f++; }\n"
                "        if (h[f] <= x) { break; }\n"
                "        h[i] = h[f];\n"
                "        i = f;\n"
                "    }\n"
                "    h[i] = x;\n"
                "    return maior;\n"
                "}\n"
                "int main(void) {\n"
                "    int h[24] = {0};\n"
                "    int n = 0;\n"
                "    int total = ler();\n"
                "    for (int i = 0; i < total; i++) { poe(h, &n, ler()); }\n"
                "    while (n > 0) { printf(\"%d \", tira(h, &n)); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void triagem_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 2, 5, 9}}, {2, {1, 4}}, {6, {5, 1, 2, 3, 4, 5}}, {5, {4, 9, 7, 5, 3}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 16), 1, 99);
    }
}

static void triagem_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    sorted(in, -1, v);
    case_print(v, in->count - 1, out, size);
}

/* Weighted, orthogonal paths. The independent oracle relaxes every
 * edge for eight passes (a shortest simple path has at most eight edges). */
static void grid_make(int i, uint32_t *rng, MissionInput *in)
{
    static const int example[9] = {1,9,9, 1,1,1, 1,1,1};
    for (int k = 0; k < 9; ++k)
        case_add(in, i == 0 ? example[k] : i == 1 ? 1 : case_pick(rng, 1, 9));
}

static void grid_expect(const MissionInput *in, char *out, size_t size)
{
    int d[9] = {0,99,99,99,99,99,99,99,99};
    for (int pass = 0; pass < 8; ++pass) {
        for (int u = 0; u < 9; ++u) {
            for (int v = 0; v < 9; ++v) {
                int x = u % 3 - v % 3, y = u / 3 - v / 3;
                if (x*x + y*y == 1 && d[u] + in->v[v] < d[v]) d[v] = d[u] + in->v[v];
            }
        }
    }
    snprintf(out, size, "Custo: %d\n", d[8]);
}

#define GRID_SEARCH \
    "int main(void) {\n" \
    "    int custo[9], d[9], feito[9] = {0};\n" \
    "    for (int i = 0; i < 9; i++) {\n" \
    "        custo[i] = ler();\n" \
    "        d[i] = 99;\n" \
    "    }\n" \
    "    d[0] = 0;\n" \
    "    while (!feito[8]) {\n" \
    "        int u = -1;\n" \
    "        int menor = 999;\n" \
    "        for (int i = 0; i < 9; i++) {\n" \
    "            if (feito[i] || d[i] == 99) {\n" \
    "                continue;\n" \
    "            }\n" \
    "            int p = prioridade(i, d[i]);\n" \
    "            if (p < menor) {\n" \
    "                u = i;\n" \
    "                menor = p;\n" \
    "            }\n" \
    "        }\n" \
    "        if (u < 0) { break; }\n" \
    "        feito[u] = 1;\n" \
    "        for (int v = 0; v < 9; v++) {\n" \
    "            int x = u % 3 - v % 3;\n" \
    "            int y = u / 3 - v / 3;\n" \
    "            if (x*x + y*y == 1) {\n" \
    "                int novo = d[u] + custo[v];\n" \
    "                d[v] = melhor(d[v], novo);\n" \
    "            }\n" \
    "        }\n" \
    "    }\n" \
    "    printf(\"Custo: %d\\n\", d[8]);\n" \
    "    return 0;\n" \
    "}\n"

/* --- the list ----------------------------------------------------------------- */

const Mission structure_missions[STRUCTURE_MISSIONS] = {
    {
        .id = "apelido", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"O apelido do rato", "The rat's nickname"},
        .brief = {"Leia dois nomes, letra por letra: o tamanho e as letras. Mostre 1 se o primeiro vem antes no dicionário, "
                  "2 se o segundo vem antes, e 0 se são iguais.",
                  "Read two names, letter by letter: the length and the letters. Print 1 if the first comes first in the "
                  "dictionary, 2 if the second does, and 0 if they are the same."},
        .hint = {"strcmp(a, b) devolve negativo se a vem antes, positivo se depois, e 0 se são iguais.",
                 "strcmp(a, b) returns negative if a comes first, positive if after, and 0 if they are equal."},
        .starter = "#include <stdio.h>\n"
                   "#include <string.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    char a[12];\n"
                   "    char b[12];\n"
                   "    int n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        a[i] = (char)ler();\n"
                   "    }\n"
                   "    a[n] = 0;\n"
                   "    n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        b[i] = (char)ler();\n"
                   "    }\n"
                   "    b[n] = 0;\n"
                   "    // Quem vem primeiro?\n"
                   "    if (strcmp(a, b) < 0) {\n"
                   "        printf(\"1\\n\");\n"
                   "    } else {\n"
                   "        printf(\"2\\n\");\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "#include <string.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    char first[12];\n"
                      "    char second[12];\n"
                      "    int n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        first[i] = (char)ler();\n"
                      "    }\n"
                      "    first[n] = 0;\n"
                      "    n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        second[i] = (char)ler();\n"
                      "    }\n"
                      "    second[n] = 0;\n"
                      "    // Which name comes first?\n"
                      "    if (strcmp(first, second) < 0) {\n"
                      "        printf(\"1\\n\");\n"
                      "    } else {\n"
                      "        printf(\"2\\n\");\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = apelido_make, .expect = apelido_expect, .par = 200,
    },
    {
        .id = "ficha", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"A ficha do rato", "The rat's record"},
        .brief = {"Leia a vida e a fome de um rato e n doses. Cada dose soma à vida e tira 1 da fome, que não fica negativa. "
                  "Mostre a ficha no fim: \"Vida: 42 Fome: 3\".",
                  "Read a rat's health and hunger and n doses. Each dose adds to health and takes 1 from hunger, which never "
                  "goes negative. Print the record at the end: \"Vida: 42 Fome: 3\"."},
        .hint = {"`*r` é a struct inteira, e atribuí-la copia. A função mudou a cópia: use `r->vida`.",
                 "`*r` is the whole struct, and assigning it copies. The function changed the copy: use `r->hp`."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "struct Rato {\n"
                   "    int vida;\n"
                   "    int fome;\n"
                   "};\n"
                   "\n"
                   "// A cura muda a ficha do rato?\n"
                   "void cura(struct Rato *r, int dose) {\n"
                   "    struct Rato copia = *r;\n"
                   "    copia.vida += dose;\n"
                   "    if (copia.fome > 0) {\n"
                   "        copia.fome--;\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    struct Rato r;\n"
                   "    r.vida = ler();\n"
                   "    r.fome = ler();\n"
                   "    int n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        cura(r, ler());\n"
                   "    }\n"
                   "    printf(\"Vida: %d Fome: %d\\n\", r.vida, r.fome);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "struct Rat {\n"
                      "    int hp;\n"
                      "    int hunger;\n"
                      "};\n"
                      "\n"
                      "// Does heal modify the rat's record?\n"
                      "void heal(struct Rat *r, int dose) {\n"
                      "    struct Rat copy = *r;\n"
                      "    copy.hp += dose;\n"
                      "    if (copy.hunger > 0) {\n"
                      "        copy.hunger--;\n"
                      "    }\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    struct Rat r;\n"
                      "    r.hp = ler();\n"
                      "    r.hunger = ler();\n"
                      "    int n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        heal(r, ler());\n"
                      "    }\n"
                      "    printf(\"Vida: %d Fome: %d\\n\", r.hp, r.hunger);\n"
                      "    return 0;\n"
                      "}\n",
        .make = ficha_make, .expect = ficha_expect, .par = 200,
    },
    {
        .id = "pilha", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Válvulas em ordem", "Valves in order"},
        .brief = {"Leia n e n comandos: k abre a válvula k, e -k fecha. A última aberta fecha primeiro. Mostre a posição, "
                  "a partir de 1, do primeiro comando que quebra a regra, ou 0: \"Erro: 3\".",
                  "Read n and n commands: k opens valve k, and -k closes it. The last opened closes first. Print the position, "
                  "from 1, of the first command that breaks the rule, or 0: \"Erro: 3\"."},
        .hint = {"Se x é negativo: topo é 0, ou pilha[topo - 1] não é -x? Então é erro. Senão, topo--.",
                 "If x is negative: is top 0, or stack[top - 1] not -x? Then it is an error. Otherwise, top--."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int pilha[20];\n"
                   "    int topo = 0;\n"
                   "    int erro = 0;\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 1; i <= n; i++) {\n"
                   "        int x = ler();\n"
                   "        if (x > 0) {\n"
                   "            // Abriu: entra no topo.\n"
                   "            pilha[topo] = x;\n"
                   "            topo++;\n"
                   "        }\n"
                   "        // E quando x é negativo?\n"
                   "        // Quem está no topo é quem deve fechar.\n"
                   "    }\n"
                   "    printf(\"Erro: %d\\n\", erro);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int stack[20];\n"
                      "    int top = 0;\n"
                      "    int err = 0;\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 1; i <= n; i++) {\n"
                      "        int x = ler();\n"
                      "        if (x > 0) {\n"
                      "            // Opened: push onto the top.\n"
                      "            stack[top] = x;\n"
                      "            top++;\n"
                      "        }\n"
                      "        // What when x is negative?\n"
                      "        // Whoever is on top must close first.\n"
                      "    }\n"
                      "    printf(\"Erro: %d\\n\", err);\n"
                      "    return 0;\n"
                      "}\n",
        .make = pilha_make, .expect = pilha_expect, .par = 200,
    },
    {
        .id = "rede", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"A rede da colônia", "The colony network"},
        .brief = {"DFS com pilha. Leia n (até 4) e a matriz n × n: 1 quando a sala i fala com a j. A partir da sala 0, quantas salas dá "
                  "para alcançar, contando a 0? Mostre \"Salas: 3\".",
                  "DFS with a stack. Read n (up to 4) and the n × n matrix: 1 when room i talks to j. From room 0, how many rooms can be "
                  "reached, counting 0? Print \"Salas: 3\"."},
        .hint = {"A sala inicial também entra na pilha: marque visto[0] = 1 antes do laço. Sem isso, um vizinho a põe de novo na pilha e ela conta duas vezes.",
                 "The starting room enters the stack too: mark seen[0] = 1 before the loop. Without that, a neighbour stacks it again and it is counted twice."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "    int mapa[6][6];\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        for (int j = 0; j < n; j++) {\n"
                   "            mapa[i][j] = ler();\n"
                   "        }\n"
                   "    }\n"
                   "    int pilha[36];\n"
                   "    int fim = 0;\n"
                   "    int visto[6] = {0};\n"
                   "    pilha[fim] = 0;\n"
                   "    fim++;\n"
                   "    int salas = 1;\n"
                   "    while (fim > 0) {\n"
                   "        fim--;\n"
                   "        int r = pilha[fim];\n"
                   "        for (int j = 0; j < n; j++) {\n"
                   "            if (mapa[r][j] == 1 && !visto[j]) {\n"
                   "                visto[j] = 1;\n"
                   "                pilha[fim] = j;\n"
                   "                fim++;\n"
                   "                salas++;\n"
                   "            }\n"
                   "        }\n"
                   "    }\n"
                   "    printf(\"Salas: %d\\n\", salas);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "    int adj[6][6];\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        for (int j = 0; j < n; j++) {\n"
                      "            adj[i][j] = ler();\n"
                      "        }\n"
                      "    }\n"
                      "    int stack[36];\n"
                      "    int top = 0;\n"
                      "    int seen[6] = {0};\n"
                      "    stack[top] = 0;\n"
                      "    top++;\n"
                      "    int rooms = 1;\n"
                      "    while (top > 0) {\n"
                      "        top--;\n"
                      "        int cur = stack[top];\n"
                      "        for (int j = 0; j < n; j++) {\n"
                      "            if (adj[cur][j] == 1 && !seen[j]) {\n"
                      "                seen[j] = 1;\n"
                      "                stack[top] = j;\n"
                      "                top++;\n"
                      "                rooms++;\n"
                      "            }\n"
                      "        }\n"
                      "    }\n"
                      "    printf(\"Salas: %d\\n\", rooms);\n"
                      "    return 0;\n"
                      "}\n",
        .make = rede_make, .expect = rede_expect, .par = 200,
    },
    {
        .id = "fila", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"O balcão da ração", "The food counter"},
        .brief = {"Leia n (até 8) e quantos bytes cada rato quer (de 1 a 5). O primeiro da fila recebe 1 byte; se ainda quer mais, "
                  "volta ao fim. Mostre a ordem em que eles vão embora: \"2 1 3 \".",
                  "Read n (up to 8) and how many bytes each rat wants (1 to 5). The first in line gets 1 byte; if it wants more, "
                  "it goes back to the end. Print the order in which they leave: \"2 1 3 \"."},
        .hint = {"if (quer[r] > 0) { fila[fim] = r; fim++; } else { mostre r }",
                 "if (wants[r] > 0) { queue[tail] = r; tail++; } else { print r }"},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int quer[9];\n"
                   "    int fila[48];\n"
                   "    int inicio = 0;\n"
                   "    int fim = 0;\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int r = 1; r <= n; r++) {\n"
                   "        quer[r] = ler();\n"
                   "        fila[fim] = r;\n"
                   "        fim++;\n"
                   "    }\n"
                   "    while (inicio < fim) {\n"
                   "        int r = fila[inicio];\n"
                   "        inicio++;\n"
                   "        quer[r]--;\n"
                   "        // Todos vão embora na primeira vez.\n"
                   "        // E quem ainda quer mais?\n"
                   "        printf(\"%d \", r);\n"
                   "    }\n"
                   "    printf(\"\\n\");\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int wants[9];\n"
                      "    int queue[48];\n"
                      "    int head = 0;\n"
                      "    int tail = 0;\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int r = 1; r <= n; r++) {\n"
                      "        wants[r] = ler();\n"
                      "        queue[tail] = r;\n"
                      "        tail++;\n"
                      "    }\n"
                      "    while (head < tail) {\n"
                      "        int r = queue[head];\n"
                      "        head++;\n"
                      "        wants[r]--;\n"
                      "        // Everyone leaves on the first turn.\n"
                      "        // What about those who still want more?\n"
                      "        printf(\"%d \", r);\n"
                      "    }\n"
                      "    printf(\"\\n\");\n"
                      "    return 0;\n"
                      "}\n",
        .make = fila_make, .expect = fila_expect, .par = 200,
    },
    {
        .id = "tabela", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Etiqueta repetida", "The repeated label"},
        .brief = {"Escreva int repetida(int *v, int n): andando pelo vetor, qual é a primeira etiqueta que já tinha aparecido? "
                  "Devolva -1 se nenhuma. As etiquetas vão de 1 a 9999.",
                  "Write int repetida(int *v, int n): walking along the array, which is the first label that had shown up before? "
                  "Return -1 if none. Labels go from 1 to 9999."},
        .hint = {"int g = v[i] % 64; enquanto tabela[g] não for 0 nem v[i], passe à próxima gaveta: g = (g + 1) % 64.",
                 "int slot = v[i] % 64; while table[slot] is neither 0 nor v[i], advance: slot = (slot + 1) % 64."},
        .starter = "// Uma gaveta para cada resto da divisão por 64.\n"
                   "// Global: começa toda em 0, que quer dizer vazia.\n"
                   "int tabela[64];\n"
                   "\n"
                   "int repetida(int *v, int n) {\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        int g = v[i] % 64;\n"
                   "        // 65 e 1 moram na mesma gaveta.\n"
                   "        // Gaveta ocupada quer dizer repetida?\n"
                   "        if (tabela[g] != 0) {\n"
                   "            return v[i];\n"
                   "        }\n"
                   "        tabela[g] = v[i];\n"
                   "    }\n"
                   "    return -1;\n"
                   "}\n",
        .starter_en = "// One slot for each remainder modulo 64.\n"
                      "// Global: starts all zeroes, meaning empty.\n"
                      "int table[64];\n"
                      "\n"
                      "int repetida(int *v, int n) {\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        int slot = v[i] % 64;\n"
                      "        // 65 and 1 hash to the same slot.\n"
                      "        // Does an occupied slot mean a duplicate?\n"
                      "        if (table[slot] != 0) {\n"
                      "            return v[i];\n"
                      "        }\n"
                      "        table[slot] = v[i];\n"
                      "    }\n"
                      "    return -1;\n"
                      "}\n",
        .function = "repetida", FILES(tabela_files),
        .make = tabela_make, .expect = tabela_expect, .par = 160,
    },
    {
        .id = "lista", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Canos em sequência", "Pipes in a row"},
        .brief = {"cano.h descreve um cano, que aponta para o próximo. Escreva insere: cria um cano com malloc, coloca-o na lista em "
                  "ordem crescente de metros e devolve o início da lista.",
                  "cano.h describes a pipe, which points at the next. Write insere: it makes a pipe with malloc, puts it in the list in "
                  "ascending order of metros and returns the start of the list."},
        .hint = {"Se a lista é vazia ou o novo é menor que o primeiro, ele é o início. Senão, ande enquanto o próximo existe e é menor.",
                 "If the list is empty or the new node is smaller than the head, it becomes the head. Else walk while next exists and is smaller."},
        .starter = "#include <stdlib.h>\n"
                   "#include \"cano.h\"\n"
                   "\n"
                   "struct Cano *insere(struct Cano *inicio,\n"
                   "                    int metros) {\n"
                   "    struct Cano *novo;\n"
                   "    novo = malloc(sizeof(struct Cano));\n"
                   "    novo->metros = metros;\n"
                   "\n"
                   "    // Entra sempre na frente. E se o primeiro\n"
                   "    // for menor? Ande até achar o lugar.\n"
                   "    novo->proximo = inicio;\n"
                   "    return novo;\n"
                   "}\n",
        .starter_en = "#include <stdlib.h>\n"
                      "#include \"cano.h\"\n"
                      "\n"
                      "struct Cano *insere(struct Cano *head,\n"
                      "                    int meters) {\n"
                      "    struct Cano *node;\n"
                      "    node = malloc(sizeof(struct Cano));\n"
                      "    node->metros = meters;\n"
                      "\n"
                      "    // Always inserts at the front. What if the\n"
                      "    // first is smaller? Walk to find its spot.\n"
                      "    node->proximo = head;\n"
                      "    return node;\n"
                      "}\n",
        .function = "insere", FILES(lista_files),
        .make = lista_make, .expect = lista_expect, .par = 420,
    },
    {
        .id = "arvore", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Até o túnel mais fundo", "To the deepest tunnel"},
        .brief = {"Cada túnel se divide em dois: esq e dir, ou NULL. Escreva int altura(struct Tunel *raiz): quantos níveis há da "
                  "entrada até o túnel mais fundo. Sem túnel nenhum, 0.",
                  "Each tunnel splits in two: esq and dir, or NULL. Write int altura(struct Tunel *root): how many levels there are from "
                  "the entrance to the deepest tunnel. With no tunnel at all, 0."},
        .hint = {"int e = altura(raiz->esq); int d = altura(raiz->dir); a altura é 1 mais a maior das duas.",
                 "int left = altura(root->esq); int right = altura(root->dir); the height is 1 plus the larger of the two."},
        .starter = "#include <stdlib.h>\n"
                   "#include \"tunel.h\"\n"
                   "\n"
                   "int altura(struct Tunel *raiz) {\n"
                   "    if (raiz == NULL) {\n"
                   "        return 0;\n"
                   "    }\n"
                   "    // Só desce pela esquerda.\n"
                   "    // E se o lado direito for mais fundo?\n"
                   "    return 1 + altura(raiz->esq);\n"
                   "}\n",
        .starter_en = "#include <stdlib.h>\n"
                      "#include \"tunel.h\"\n"
                      "\n"
                      "int altura(struct Tunel *root) {\n"
                      "    if (root == NULL) {\n"
                      "        return 0;\n"
                      "    }\n"
                      "    // Only descends on the left.\n"
                      "    // What if the right side is deeper?\n"
                      "    return 1 + altura(root->esq);\n"
                      "}\n",
        .function = "altura", FILES(arvore_files),
        .make = arvore_make, .expect = arvore_expect, .par = 200,
    },
    {
        .id = "triagem", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"O mais urgente primeiro", "The most urgent first"},
        .brief = {"Num heap, h[0] é o maior, e nenhum pai é menor que os filhos: o pai de i é (i - 1) / 2. Escreva void poe(int *h, "
                  "int *n, int x), que guarda x e mantém a regra. tira(), em teste.c, já tira o maior.",
                  "In a heap, h[0] is the largest, and no parent is smaller than its children: i's parent is (i - 1) / 2. Write void "
                  "poe(int *h, int *n, int x), which keeps x and the rule. tira(), in teste.c, already takes the largest."},
        .hint = {"while (i > 0 && h[(i - 1) / 2] < x): desça o pai para i, e suba i para o lugar do pai.",
                 "while (i > 0 && h[(i - 1) / 2] < x): bring the parent down to i, and move i up to the parent's place."},
        .starter = "void poe(int *h, int *n, int x) {\n"
                   "    int i = *n;\n"
                   "    *n = *n + 1;\n"
                   "\n"
                   "    // Entra no fim. Mas e se x for maior que\n"
                   "    // o pai, que mora em (i - 1) / 2?\n"
                   "    h[i] = x;\n"
                   "}\n",
        .starter_en = "void poe(int *h, int *n, int x) {\n"
                      "    int i = *n;\n"
                      "    *n = *n + 1;\n"
                      "\n"
                      "    // Placed at the end. What if x is larger\n"
                      "    // than its parent at (i - 1) / 2?\n"
                      "    h[i] = x;\n"
                      "}\n",
        .function = "poe", FILES(triagem_files),
        .make = triagem_make, .expect = triagem_expect, .par = 500,
    },
    {
        .id = "pesos", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Dijkstra e os pesos", "Dijkstra and weights"},
        .brief = {"Leia 9 custos de 1 a 9, linha a linha em 3x3. Vá de 0 a 8 sem diagonais. Pague ao entrar, partida grátis. Mostre \"Custo: 4\" para o primeiro mapa. Complete melhor.",
                  "Read 9 costs from 1 to 9 in row order on a 3x3 grid. Go from 0 to 8 without diagonals. Pay on entry, start free. Print \"Custo: 4\" on the first map. Complete melhor."},
        .hint = {"A fila da BFS escolhia por passos. Aqui sai primeiro o menor custo acumulado. Se novo for menor que atual, guarde novo. O 99 marca uma casa ainda sem caminho.",
                 "BFS chose by step count. Now pick the lowest total cost first. Return next_cost if it is less than cur_cost. 99 marks an unreached cell."},
        .starter = "#include <stdio.h>\n"
                   "int melhor(int atual, int novo) {\n"
                   "    // TODO: menor custo / lower cost\n"
                   "    return atual;\n"
                   "}\n"
                   "int prioridade(int i, int g) {\n"
                   "    return g;\n"
                   "}\n" GRID_SEARCH,
        .starter_en = "#include <stdio.h>\n"
                      "int melhor(int cur_cost, int next_cost) {\n"
                      "    // TODO: return the lower cost\n"
                      "    return cur_cost;\n"
                      "}\n"
                      "int prioridade(int i, int g) {\n"
                      "    return g;\n"
                      "}\n" GRID_SEARCH,
        .make = grid_make, .expect = grid_expect, .par = 12000,
    },
    {
        .id = "estrela", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"A* até o ninho", "A* to the nest"},
        .brief = {"Leia 9 custos de 1 a 9 em 3x3, por linha. De 0 a 8, sem diagonais, pague ao entrar. A partida é grátis. O guia olha só a distância restante e cai nas casas caras. Corrija a prioridade. Mostre \"Custo: 4\" no primeiro mapa.",
                  "Read 9 costs from 1 to 9 in row order on a 3x3 grid. From 0 to 8, no diagonals, pay on entry. Start free. Looking only at distance left leads to expensive tiles. Fix priority. Print \"Custo: 4\" on the first map."},
        .hint = {"g é o custo já pago. h conta passos até o canto. Cada passo custa pelo menos 1, então h nunca exagera. Compare g + h, mas mostre só o custo pago. Com h zero, teste Dijkstra.",
                 "g is the cost paid. h counts steps to the corner. Each step costs at least 1, so h never overestimates. Compare g + h, but print only the paid cost. Try Dijkstra with zero h."},
        .starter = "#include <stdio.h>\n"
                   "int prioridade(int i, int g) {\n"
                   "    int h = 2 - i%3 + 2 - i/3;\n"
                   "    // TODO: e g? / and g?\n    return h;\n"
                   "}\n"
                   "int melhor(int atual, int novo) {\n"
                   "    return novo < atual ? novo : atual;\n"
                   "}\n" GRID_SEARCH,
        .starter_en = "#include <stdio.h>\n"
                      "int prioridade(int i, int g) {\n"
                      "    int h = 2 - i%3 + 2 - i/3;\n"
                      "    // TODO: include g (cost paid so far)\n    return h;\n"
                      "}\n"
                      "int melhor(int cur_cost, int next_cost) {\n"
                      "    return next_cost < cur_cost ? next_cost : cur_cost;\n"
                      "}\n" GRID_SEARCH,
        .make = grid_make, .expect = grid_expect, .par = 12000,
    },
};
