/* Act 7: what else a network tells: its pieces, an order for what depends
 * on something, and the cheapest way to join everything. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/campaign_parts.h"

/* --- pieces ------------------------------------------------------------------- */

static void ilhas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {3, 1, 0, 1}},             /* two rooms joined, one alone */
        {6, {4, 2, 0, 1, 2, 3}},       /* two pairs */
        {2, {3, 0}},                   /* no corridor */
        {6, {3, 2, 2, 1, 1, 0}},       /* all in one piece, told backwards */
        {2, {1, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = case_pick(rng, 2, 8);
    const int m = case_pick(rng, 1, n);
    case_add(in, n);
    case_add(in, m);
    for (int k = 0; k < m; k++) {
        const int a = case_pick(rng, 0, n - 1);
        case_add(in, a);
        case_add(in, (a + case_pick(rng, 1, n - 1)) % n);
    }
}

static void ilhas_expect(const MissionInput *in, char *out, size_t size)
{
    const int n = in->v[0];
    const int m = in->v[1];
    int group[8];
    int pieces = n;
    for (int r = 0; r < n; r++) {
        group[r] = r;
    }
    for (int k = 0; k < m; k++) {
        const int from = group[in->v[2 + 2 * k]];
        const int to = group[in->v[3 + 2 * k]];
        pieces -= from != to;
        for (int r = 0; r < n; r++) {
            group[r] = group[r] == from ? to : group[r];
        }
    }
    snprintf(out, size, "Ilhas: %d\n", pieces);
}

/* --- an order ----------------------------------------------------------------- */

static void boot_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {2, 1, 2, 1}},             /* 2 before 1 */
        {6, {3, 2, 3, 2, 2, 1}},       /* a chain, from the last */
        {2, {2, 0}},                   /* nobody waits */
        {6, {2, 2, 1, 2, 2, 1}},       /* each waits for the other */
        {8, {3, 3, 1, 2, 2, 3, 1, 3}},
        {8, {4, 3, 1, 2, 2, 3, 3, 2}}, /* only part of it can start */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = case_pick(rng, 3, 7);
    const int m = case_pick(rng, 2, 9);
    const bool loops = case_pick(rng, 0, 3) == 0;
    int place[8]; /* a hidden order, that most cases respect */
    for (int s = 0; s < n; s++) {
        place[s] = s + 1;
    }
    for (int s = n - 1; s > 0; s--) {
        const int k = case_pick(rng, 0, s);
        const int swap = place[s];
        place[s] = place[k];
        place[k] = swap;
    }
    case_add(in, n);
    case_add(in, m);
    for (int k = 0; k < m; k++) {
        const int a = case_pick(rng, 0, n - 2);
        const int b = case_pick(rng, a + 1, n - 1);
        const bool turned = loops && case_pick(rng, 0, 2) == 0;
        case_add(in, place[turned ? b : a]);
        case_add(in, place[turned ? a : b]);
    }
}

/* Takes whoever waits for nobody, the smallest number first. */
static void boot_expect(const MissionInput *in, char *out, size_t size)
{
    const int n = in->v[0];
    const int m = in->v[1];
    int waits[8] = {0};
    bool gone[8] = {false};
    int32_t order[8];
    int started = 0;
    for (int k = 0; k < m; k++) {
        waits[in->v[3 + 2 * k]]++;
    }
    for (int s = 1; s <= n; s++) {
        if (gone[s] || waits[s] > 0) {
            continue;
        }
        gone[s] = true;
        order[started++] = s;
        for (int k = 0; k < m; k++) {
            waits[in->v[3 + 2 * k]] -= in->v[2 + 2 * k] == s;
        }
        s = 0; /* look again from the first */
    }
    if (started < n) {
        snprintf(out, size, "Ciclo\n");
    } else {
        case_print(order, n, out, size);
    }
}

/* Any order in which nobody starts before what it waits for. */
static bool boot_accepts(const MissionInput *in, const char *got)
{
    const int n = in->v[0];
    const int m = in->v[1];
    int at[8] = {0};
    for (int k = 1; k <= n; k++) {
        char *end;
        const long s = strtol(got, &end, 10);
        if (end == got || s < 1 || s > n || at[s] != 0) {
            return false;
        }
        at[s] = k;
        got = end;
    }
    for (int k = 0; k < m; k++) {
        if (at[in->v[2 + 2 * k]] >= at[in->v[3 + 2 * k]]) {
            return false;
        }
    }
    return got[strspn(got, " \r\n")] == 0;
}

/* --- joining everything ------------------------------------------------------- */

static const VmFile cabos_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int raiz(int *pai, int s);\n"
                "int main(void) {\n"
                "    int pai[8] = {0};\n"
                "    int n = ler();\n"
                "    int m = ler();\n"
                "    int total = 0;\n"
                "    // No começo, cada sala é um grupo.\n"
                "    for (int s = 0; s < n; s++) { pai[s] = s; }\n"
                "    // Os cabos vêm do mais barato ao mais caro.\n"
                "    for (int i = 0; i < m; i++) {\n"
                "        int a = raiz(pai, ler());\n"
                "        int b = raiz(pai, ler());\n"
                "        int preco = ler();\n"
                "        if (a != b) {\n"
                "            pai[a] = b;\n"
                "            total += preco;\n"
                "        }\n"
                "    }\n"
                "    printf(\"Cabos: %d\\n\", total);\n"
                "    return 0;\n"
                "}\n"},
};

/* The first cables may already join all: then the rest are to be left. */
static void cabos_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {2, 1, 0, 1, 7}},
        {8, {3, 2, 0, 1, 2, 1, 2, 3}},
    };
    static const int32_t closing[] = {4, 5, 0, 1, 1, 1, 2, 2, 2, 3, 3, 0, 3, 5, 0, 2, 9}; /* a chain, and two rings */
    if (FIXED(cases, i, in)) {
        return;
    }
    if (i == 2) {
        for (size_t k = 0; k < sizeof closing / sizeof closing[0]; k++) {
            case_add(in, closing[k]);
        }
        return;
    }
    const int n = case_pick(rng, 3, 6);
    const int m = case_pick(rng, n, 7);
    int price = 0;
    case_add(in, n);
    case_add(in, m);
    for (int k = 0; k < m; k++) {
        const int a = case_pick(rng, 0, n - 1);
        price += case_pick(rng, 1, 5);
        case_add(in, a);
        case_add(in, (a + case_pick(rng, 1, n - 1)) % n);
        case_add(in, price);
    }
}

static void cabos_expect(const MissionInput *in, char *out, size_t size)
{
    const int n = in->v[0];
    int group[8];
    int total = 0;
    for (int s = 0; s < n; s++) {
        group[s] = s;
    }
    for (int k = 0; k < in->v[1]; k++) {
        const int from = group[in->v[2 + 3 * k]];
        const int to = group[in->v[3 + 3 * k]];
        total += from != to ? in->v[4 + 3 * k] : 0;
        for (int s = 0; s < n; s++) {
            group[s] = group[s] == from ? to : group[s];
        }
    }
    snprintf(out, size, "Cabos: %d\n", total);
}

/* --- the list ----------------------------------------------------------------- */

const Mission network_missions[NETWORK_MISSIONS] = {
    {
        .id = "ilhas", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Ilhas na rede", "Islands in the network"},
        .brief = {"Leia n salas (até 8), m corredores e os m pares de salas que eles ligam, nos dois sentidos. Salas ligadas, mesmo "
                  "por outras, formam uma ilha. Mostre quantas há: \"Ilhas: 2\".",
                  "Read n rooms (up to 8), m corridors and the m pairs of rooms they join, both ways. Rooms joined, even through "
                  "others, make an island. Print how many there are: \"Ilhas: 2\"."},
        .hint = {"for (int s = 0; s < n; s++) { if (!visto[s]) { ilhas++; visita(s); } }",
                 "for (int r = 0; r < n; r++) { if (!seen[r]) { islands++; visit(r); } }"},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int liga[8][8];\n"
                   "int visto[8];\n"
                   "int n;\n"
                   "\n"
                   "// Marca a sala s e todas a que ela leva.\n"
                   "void visita(int s) {\n"
                   "    visto[s] = 1;\n"
                   "    for (int j = 0; j < n; j++) {\n"
                   "        if (liga[s][j] && !visto[j]) {\n"
                   "            visita(j);\n"
                   "        }\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    n = ler();\n"
                   "    int m = ler();\n"
                   "    for (int i = 0; i < m; i++) {\n"
                   "        int a = ler();\n"
                   "        int b = ler();\n"
                   "        liga[a][b] = 1;\n"
                   "        liga[b][a] = 1;\n"
                   "    }\n"
                   "    int ilhas = 0;\n"
                   "    // A ilha da sala 0. E as salas que\n"
                   "    // continuam sem visita?\n"
                   "    visita(0);\n"
                   "    ilhas++;\n"
                   "    printf(\"Ilhas: %d\\n\", ilhas);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int joined[8][8];\n"
                      "int seen[8];\n"
                      "int n;\n"
                      "\n"
                      "// Marks room r and every room it leads to.\n"
                      "void visit(int r) {\n"
                      "    seen[r] = 1;\n"
                      "    for (int j = 0; j < n; j++) {\n"
                      "        if (joined[r][j] && !seen[j]) {\n"
                      "            visit(j);\n"
                      "        }\n"
                      "    }\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    n = ler();\n"
                      "    int m = ler();\n"
                      "    for (int i = 0; i < m; i++) {\n"
                      "        int a = ler();\n"
                      "        int b = ler();\n"
                      "        joined[a][b] = 1;\n"
                      "        joined[b][a] = 1;\n"
                      "    }\n"
                      "    int islands = 0;\n"
                      "    // The island of room 0. What about the\n"
                      "    // rooms still not visited?\n"
                      "    visit(0);\n"
                      "    islands++;\n"
                      "    printf(\"Ilhas: %d\\n\", islands);\n"
                      "    return 0;\n"
                      "}\n",
        .make = ilhas_make, .expect = ilhas_expect, .par = 420,
    },
    {
        .id = "boot", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"A ordem do boot", "The boot order"},
        .brief = {"Leia n serviços (1 a n, até 7), m regras e os m pares a b: a precisa ligar antes de b. Mostre uma ordem que respeite "
                  "todas: \"2 1 3 \". Se não há nenhuma, mostre \"Ciclo\".",
                  "Read n services (1 to n, up to 7), m rules and the m pairs a b: a must start before b. Print an order that respects "
                  "them all: \"2 1 3 \". If there is none, print \"Ciclo\"."},
        .hint = {"Quando s liga, quem esperava por ele espera um a menos: espera[para[i]]--. Se chegou a 0, entra no fim da fila.",
                 "When s starts, whoever waited for it waits for one less: waits[to[i]]--. If it reached 0, it joins the queue."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int de[10];\n"
                   "    int para[10];\n"
                   "    int espera[8] = {0};\n"
                   "    int fila[8];\n"
                   "    int inicio = 0;\n"
                   "    int fim = 0;\n"
                   "    int n = ler();\n"
                   "    int m = ler();\n"
                   "\n"
                   "    for (int i = 0; i < m; i++) {\n"
                   "        de[i] = ler();\n"
                   "        para[i] = ler();\n"
                   "        espera[para[i]]++;\n"
                   "    }\n"
                   "    // Quem não espera ninguém já pode ligar.\n"
                   "    for (int s = 1; s <= n; s++) {\n"
                   "        if (espera[s] == 0) {\n"
                   "            fila[fim] = s;\n"
                   "            fim++;\n"
                   "        }\n"
                   "    }\n"
                   "    while (inicio < fim) {\n"
                   "        int s = fila[inicio];\n"
                   "        inicio++;\n"
                   "        for (int i = 0; i < m; i++) {\n"
                   "            if (de[i] == s) {\n"
                   "                // s ligou. O que muda para\n"
                   "                // para[i], que esperava?\n"
                   "            }\n"
                   "        }\n"
                   "    }\n"
                   "    if (fim < n) {\n"
                   "        printf(\"Ciclo\\n\");\n"
                   "        return 0;\n"
                   "    }\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        printf(\"%d \", fila[i]);\n"
                   "    }\n"
                   "    printf(\"\\n\");\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int from[10];\n"
                      "    int to[10];\n"
                      "    int waits[8] = {0};\n"
                      "    int queue[8];\n"
                      "    int head = 0;\n"
                      "    int tail = 0;\n"
                      "    int n = ler();\n"
                      "    int m = ler();\n"
                      "\n"
                      "    for (int i = 0; i < m; i++) {\n"
                      "        from[i] = ler();\n"
                      "        to[i] = ler();\n"
                      "        waits[to[i]]++;\n"
                      "    }\n"
                      "    // Whoever waits for nobody can start.\n"
                      "    for (int s = 1; s <= n; s++) {\n"
                      "        if (waits[s] == 0) {\n"
                      "            queue[tail] = s;\n"
                      "            tail++;\n"
                      "        }\n"
                      "    }\n"
                      "    while (head < tail) {\n"
                      "        int s = queue[head];\n"
                      "        head++;\n"
                      "        for (int i = 0; i < m; i++) {\n"
                      "            if (from[i] == s) {\n"
                      "                // s started. What changes for\n"
                      "                // to[i], which was waiting?\n"
                      "            }\n"
                      "        }\n"
                      "    }\n"
                      "    if (tail < n) {\n"
                      "        printf(\"Ciclo\\n\");\n"
                      "        return 0;\n"
                      "    }\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        printf(\"%d \", queue[i]);\n"
                      "    }\n"
                      "    printf(\"\\n\");\n"
                      "    return 0;\n"
                      "}\n",
        .make = boot_make, .expect = boot_expect, .accepts = boot_accepts, .par = 520,
    },
    {
        .id = "cabos", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Menos cabo, tudo ligado", "Less cable, all joined"},
        .brief = {"Escreva int raiz(int *pai, int s): segue pai[s], pai[pai[s]]... até a sala que é pai de si mesma. teste.c usa a raiz "
                  "para saber se um cabo liga dois grupos ou só fecha uma volta.",
                  "Write int raiz(int *pai, int s): it follows pai[s] (its parent), pai[pai[s]]... up to the room that is its own "
                  "parent. teste.c uses that root to tell whether a cable joins two groups or only closes a ring."},
        .hint = {"while (pai[s] != s) { s = pai[s]; } e só então return s;",
                 "while (pai[s] != s) { s = pai[s]; } and only then return s;"},
        .starter = "int raiz(int *pai, int s) {\n"
                   "    // Sobe um degrau só. E se pai[s]\n"
                   "    // também tiver um pai?\n"
                   "    return pai[s];\n"
                   "}\n",
        .starter_en = "int raiz(int *pai, int s) {\n"
                      "    // Climbs one step only. What if pai[s]\n"
                      "    // has a parent too?\n"
                      "    return pai[s];\n"
                      "}\n",
        .function = "raiz", FILES(cabos_files),
        .make = cabos_make, .expect = cabos_expect, .par = 200,
    },
};
