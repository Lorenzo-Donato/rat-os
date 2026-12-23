/* Act 7: a stack, a network and a queue. */
#include <stdio.h>

#include "core/campaign_parts.h"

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

const Mission chain_missions[CHAIN_MISSIONS] = {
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
};
