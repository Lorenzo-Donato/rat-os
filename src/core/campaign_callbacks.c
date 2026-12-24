/* Pointers to functions: as an argument, in a table, as the state of a
 * machine and in a list of listeners. */
#include <stdio.h>

#include "core/campaign_parts.h"

/* --- cada -------------------------------------------------------------------- */

static const VmFile cada_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void cada(int *v, int n, int (*f)(int));\n"
                "int dobra(int x) { return x * 2; }\n"
                "int nega(int x) { return -x; }\n"
                "int limita(int x) { return x > 9 ? 9 : x; }\n"
                "int main(void) {\n"
                "    int (*ordens[])(int) = {dobra, nega, limita};\n"
                "    int v[20];\n"
                "    int qual = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    cada(v, n, ordens[qual]);\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void cada_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {0, 3, 1, 2, 3}},
        {4, {1, 2, 5, -6}},
        {5, {2, 3, 4, 9, 20}},
        {3, {0, 1, 7}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    case_add(in, case_pick(rng, 0, 2));
    case_list(in, rng, case_pick(rng, 2, 18), -20, 20);
}

static int obey(int which, int x) { return which == 0 ? x * 2 : which == 1 ? -x : x > 9 ? 9 : x; }

static void cada_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = (int)in->v[1];
    for (int i = 0; i < n; i++) {
        v[i] = obey((int)in->v[0], (int)in->v[2 + i]);
    }
    case_print(v, n, out, size);
}

/* --- despacho ---------------------------------------------------------------- */

static void despacho_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 0, 5, 1, 4, 2, 9}},
        {5, {2, 0, 2, 7, 3}},  /* an order nobody answers */
        {5, {2, 3, 1, 1, 1}},  /* one past the end */
        {5, {2, -1, 4, 0, 4}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 3, 11);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, -1, 4));
        case_add(in, case_pick(rng, 0, 9));
    }
}

static void despacho_expect(const MissionInput *in, char *out, size_t size)
{
    int energy = 10, ignored = 0;
    for (int k = 1; k + 1 < in->count; k += 2) {
        const int order = (int)in->v[k], v = (int)in->v[k + 1];
        energy += order == 0 ? v : order == 1 ? -v : order == 2;
        ignored += order < 0 || order > 2;
    }
    snprintf(out, size, "Energia: %d\nIgnoradas: %d\n", energy, ignored);
}

/* --- maquina ----------------------------------------------------------------- */

static void maquina_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 8, 9, 3, 0}},
        {4, {3, 8, 2, 1}},     /* a false alarm */
        {4, {3, 5, 6, 5}},     /* 5 is not more than 5 */
        {6, {5, 9, 9, 0, 9, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 5, 20);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 3) == 0 ? 0 : case_pick(rng, 2, 9));
    }
}

static void maquina_expect(const MissionInput *in, char *out, size_t size)
{
    char state = 'P';
    size_t used = 0;
    for (int i = 1; i < in->count; i++) {
        const bool loud = in->v[i] > 5;
        state = state == 'P' ? (loud ? 'I' : 'P') : state == 'I' ? (loud ? 'C' : 'P') : (in->v[i] == 0 ? 'P' : 'C');
        used += (size_t)snprintf(out + used, size - used, "%c ", state);
    }
    snprintf(out + used, size - used, "\n");
}

/* --- eventos ----------------------------------------------------------------- */

static const VmFile eventos_files[] = {
    {"eventos.h", "typedef void (*Ouvinte)(void *quem, int evento);\n"
                  "typedef struct {\n"
                  "    Ouvinte chama[8];\n"
                  "    void *quem[8];\n"
                  "    int n;\n"
                  "} Canal;\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"eventos.h\"\n"
                "void assina(Canal *c, Ouvinte f, void *quem);\n"
                "void publica(Canal *c, int evento);\n"
                "void soma(void *quem, int evento) { *(int *)quem += evento; }\n"
                "void conta(void *quem, int evento) { ++*(int *)quem; }\n"
                "void maior(void *quem, int evento) {\n"
                "    int *m = quem;\n"
                "    if (evento > *m) { *m = evento; }\n"
                "}\n"
                "int main(void) {\n"
                "    Canal c = {.n = 0};\n"
                "    int total = 0, topo = 0, depois = 0;\n"
                "    assina(&c, soma, &total);\n"
                "    assina(&c, maior, &topo);\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        publica(&c, ler());\n"
                "        // Este chega atrasado: perde o primeiro.\n"
                "        if (i == 0) { assina(&c, conta, &depois); }\n"
                "    }\n"
                "    printf(\"Soma: %d\\nMaior: %d\\nDepois: %d\\n\", total, topo, depois);\n"
                "    return 0;\n"
                "}\n"},
};

static void eventos_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 2, 7, 4}}, {2, {1, 5}}, {3, {2, 9, 1}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 3, 9), 1, 30);
    }
}

static void eventos_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "Soma: %d\nMaior: %d\nDepois: %d\n", sum, largest(in->v + 1, in->count - 1), in->count - 2);
}

/* --- the list ---------------------------------------------------------------- */

const Mission callback_missions[CALLBACK_MISSIONS] = {
    {
        .id = "cada", .act = 5, .concept = CONCEPT_CALLBACKS,
        .title = {"Uma ordem para todos", "One order for all"},
        .brief = {"Escreva void cada(int *v, int n, int (*f)(int)): troca cada valor de v pelo que f devolve para ele. f "
                  "é uma função que chega como argumento: cada não sabe qual, só a chama.",
                  "Write void cada(int *v, int n, int (*f)(int)): it replaces each value of v with what f returns for "
                  "it. f is a function that arrives as an argument: cada does not know which, it just calls it."},
        .hint = {"f(v[i]) calcula e devolve, mas não muda v[i] sozinha. Guarde a resposta: v[i] = f(v[i]);",
                 "f(v[i]) computes and returns, but does not change v[i] by itself. Keep the answer: v[i] = f(v[i]);"},
        .starter = "// f: recebe um int e devolve um int.\n"
                   "void cada(int *v, int n, int (*f)(int)) {\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        // Onde fica a resposta de f?\n"
                   "        f(v[i]);\n"
                   "    }\n"
                   "}\n",
        .starter_en = "// f: takes an int and returns an int.\n"
                      "void cada(int *v, int n, int (*f)(int)) {\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        // Where does the answer of f go?\n"
                      "        f(v[i]);\n"
                      "    }\n"
                      "}\n",
        .function = "cada", FILES(cada_files),
        .make = cada_make, .expect = cada_expect, .need = NEED_CALLBACK, .par = 165,
    },
    {
        .id = "despacho", .act = 8, .concept = CONCEPT_CALLBACKS,
        .title = {"A central de ordens", "The order desk"},
        .brief = {"Leia n pares: ordem e valor. A tabela diz que função atende cada ordem: 0 come, 1 cava, 2 dorme. "
                  "Ordem fora da tabela é ignorada e contada. O rato começa com 10: mostre \"Energia: 12\" e "
                  "\"Ignoradas: 1\".",
                  "Read n pairs: order and value. The table says which function answers each order: 0 eats, 1 digs, 2 "
                  "sleeps. An order outside the table is ignored and counted. The rat starts with 10: print \"Energia: "
                  "12\" and \"Ignoradas: 1\"."},
        .hint = {"Antes de tabela[ordem], confira que 0 <= ordem e ordem < 3. Se não for, ignoradas++; e siga para o "
                 "próximo par.",
                 "Before table[order], check that 0 <= order and order < 3. If not, ignored++; and go on to the next "
                 "pair."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int come(int energia, int v) {\n"
                   "    return energia + v;\n"
                   "}\n"
                   "int cava(int energia, int v) {\n"
                   "    return energia - v;\n"
                   "}\n"
                   "int dorme(int energia, int v) {\n"
                   "    return energia + 1;\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    int (*tabela[])(int, int) = {\n"
                   "        come, cava, dorme};\n"
                   "    int energia = 10;\n"
                   "    int ignoradas = 0;\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        int ordem = ler();\n"
                   "        int valor = ler();\n"
                   "        // E se a ordem for 7?\n"
                   "        energia = tabela[ordem](energia, valor);\n"
                   "    }\n"
                   "\n"
                   "    printf(\"Energia: %d\\n\", energia);\n"
                   "    printf(\"Ignoradas: %d\\n\", ignoradas);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int eat(int energy, int v) {\n"
                      "    return energy + v;\n"
                      "}\n"
                      "int dig(int energy, int v) {\n"
                      "    return energy - v;\n"
                      "}\n"
                      "int sleep(int energy, int v) {\n"
                      "    return energy + 1;\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    int (*table[])(int, int) = {\n"
                      "        eat, dig, sleep};\n"
                      "    int energy = 10;\n"
                      "    int ignored = 0;\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        int order = ler();\n"
                      "        int value = ler();\n"
                      "        // What if the order is 7?\n"
                      "        energy = table[order](energy, value);\n"
                      "    }\n"
                      "\n"
                      "    printf(\"Energia: %d\\n\", energy);\n"
                      "    printf(\"Ignoradas: %d\\n\", ignored);\n"
                      "    return 0;\n"
                      "}\n",
        .make = despacho_make, .expect = despacho_expect, .need = NEED_CALLBACK, .par = 82,
    },
    {
        .id = "maquina", .act = 8, .concept = CONCEPT_CALLBACKS,
        .title = {"O guarda de três estados", "The three-state guard"},
        .brief = {"O guarda patrulha (P), investiga (I) ou caça (C), e g.age é a função do estado. Leia n ruídos. Em P, "
                  "mais de 5 leva a I. Em I, mais de 5 leva a C; senão, a P. Em C, só o silêncio (0) leva a P. Mostre a "
                  "letra após cada ruído.",
                  "The guard patrols (P), investigates (I) or chases (C), and g.act is the function of the state. Read n "
                  "noises. In P, more than 5 leads to I. In I, more than 5 leads to C; else, to P. In C, only silence "
                  "(0) leads to P. Print the letter after each noise."},
        .hint = {"Trocar de estado é trocar o ponteiro: g->age = patrulha; Falta um else em investiga, para quando o "
                 "ruído é 5 ou menos.",
                 "Changing state is changing the pointer: g->act = patrol; An else is missing in investigate, for when "
                 "the noise is 5 or less."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "typedef struct Guarda Guarda;\n"
                   "struct Guarda {\n"
                   "    void (*age)(Guarda *g, int ruido);\n"
                   "    char letra;\n"
                   "};\n"
                   "void patrulha(Guarda *g, int ruido);\n"
                   "void investiga(Guarda *g, int ruido);\n"
                   "void caca(Guarda *g, int ruido);\n"
                   "\n"
                   "void vira(Guarda *g, void (*novo)(Guarda *, int),\n"
                   "          char letra) {\n"
                   "    g->age = novo;\n"
                   "    g->letra = letra;\n"
                   "}\n"
                   "\n"
                   "void patrulha(Guarda *g, int ruido) {\n"
                   "    if (ruido > 5) {\n"
                   "        vira(g, investiga, 'I');\n"
                   "    }\n"
                   "}\n"
                   "void investiga(Guarda *g, int ruido) {\n"
                   "    if (ruido > 5) {\n"
                   "        vira(g, caca, 'C');\n"
                   "    }\n"
                   "    // E se era só um rangido?\n"
                   "}\n"
                   "void caca(Guarda *g, int ruido) {\n"
                   "    if (ruido == 0) {\n"
                   "        vira(g, patrulha, 'P');\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    Guarda g = {patrulha, 'P'};\n"
                   "    int n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        g.age(&g, ler());\n"
                   "        printf(\"%c \", g.letra);\n"
                   "    }\n"
                   "    printf(\"\\n\");\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "typedef struct Guard Guard;\n"
                      "struct Guard {\n"
                      "    void (*act)(Guard *g, int noise);\n"
                      "    char letter;\n"
                      "};\n"
                      "void patrol(Guard *g, int noise);\n"
                      "void investigate(Guard *g, int noise);\n"
                      "void chase(Guard *g, int noise);\n"
                      "\n"
                      "void become(Guard *g, void (*next)(Guard *, int),\n"
                      "            char letter) {\n"
                      "    g->act = next;\n"
                      "    g->letter = letter;\n"
                      "}\n"
                      "\n"
                      "void patrol(Guard *g, int noise) {\n"
                      "    if (noise > 5) {\n"
                      "        become(g, investigate, 'I');\n"
                      "    }\n"
                      "}\n"
                      "void investigate(Guard *g, int noise) {\n"
                      "    if (noise > 5) {\n"
                      "        become(g, chase, 'C');\n"
                      "    }\n"
                      "    // What if it was just a creak?\n"
                      "}\n"
                      "void chase(Guard *g, int noise) {\n"
                      "    if (noise == 0) {\n"
                      "        become(g, patrol, 'P');\n"
                      "    }\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    Guard g = {patrol, 'P'};\n"
                      "    int n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        g.act(&g, ler());\n"
                      "        printf(\"%c \", g.letter);\n"
                      "    }\n"
                      "    printf(\"\\n\");\n"
                      "    return 0;\n"
                      "}\n",
        .make = maquina_make, .expect = maquina_expect, .need = NEED_CALLBACK, .par = 130,
    },
    {
        .id = "eventos", .act = 8, .concept = CONCEPT_CALLBACKS,
        .title = {"Quem quer saber?", "Who wants to know?"},
        .brief = {"Um Canal guarda até 8 ouvintes: a função a chamar e um void *quem, que ela recebe de volta. Escreva "
                  "void assina(Canal *c, Ouvinte f, void *quem) e void publica(Canal *c, int evento), que chama todos, "
                  "na ordem.",
                  "A Canal (channel) keeps up to 8 listeners: the function to call and a void *quem (who), which it gets "
                  "back. Write void assina(Canal *c, Ouvinte f, void *quem) and void publica(Canal *c, int evento), "
                  "which calls them all, in order."},
        .hint = {"publica percorre de 0 a c->n - 1 e chama c->chama[i](c->quem[i], evento). Cada ouvinte recebe o seu "
                 "próprio quem.",
                 "publica goes from 0 to c->n - 1 and calls c->chama[i](c->quem[i], evento). Each listener gets its own "
                 "quem."},
        .starter = "#include \"eventos.h\"\n"
                   "\n"
                   "void assina(Canal *c, Ouvinte f, void *quem) {\n"
                   "    c->chama[c->n] = f;\n"
                   "    c->quem[c->n] = quem;\n"
                   "    c->n++;\n"
                   "}\n"
                   "\n"
                   "void publica(Canal *c, int evento) {\n"
                   "    // Só um deles fica sabendo?\n"
                   "    c->chama[0](c->quem[0], evento);\n"
                   "}\n",
        .starter_en = "#include \"eventos.h\"\n"
                      "\n"
                      "void assina(Canal *c, Ouvinte f, void *quem) {\n"
                      "    c->chama[c->n] = f;\n"
                      "    c->quem[c->n] = quem;\n"
                      "    c->n++;\n"
                      "}\n"
                      "\n"
                      "void publica(Canal *c, int evento) {\n"
                      "    // Does only one of them get to know?\n"
                      "    c->chama[0](c->quem[0], evento);\n"
                      "}\n",
        .function = "publica", FILES(eventos_files),
        .make = eventos_make, .expect = eventos_expect, .need = NEED_CALLBACK, .par = 220,
    },
};
