/* Act 7: a hash table, a list, a tree, a heap and searches on a grid. */
#include <stdio.h>

#include "core/campaign_parts.h"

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

const Mission index_missions[INDEX_MISSIONS] = {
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
        .empty_case = 2, .make = arvore_make, .expect = arvore_expect, .par = 200,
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
