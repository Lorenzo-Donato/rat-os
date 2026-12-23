/* Chapter 11, The Arena: the Arena Allocator. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "memories/exercises.h"

/* --- arena_alloc ---------------------------------------------------------------- */

static const VmFile alloc_files[] = {
    {"arena.h", "typedef struct {\n"
                "    char *base;\n"
                "    int capacidade;\n"
                "    int usado;\n"
                "} Arena;\n"
                "void *arena_alloc(Arena *a, int bytes);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"arena.h\"\n"
                "static char area[256];\n"
                "int main(void)\n"
                "{\n"
                "    Arena a = {area, 0, 0};\n"
                "    a.capacidade = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int bytes = ler();\n"
                "        char *p = arena_alloc(&a, bytes);\n"
                "        if (p == NULL) {\n"
                "            printf(\"NULL \");\n"
                "        } else {\n"
                "            for (int k = 0; k < bytes; k++) {\n"
                "                p[k] = i;\n"
                "            }\n"
                "            printf(\"%d \", (int)(p - a.base));\n"
                "        }\n"
                "    }\n"
                "    printf(\"= %d\\n\", a.usado);\n"
                "    return 0;\n"
                "}\n"},
};

/* The capacity, how many requests, and their sizes. */
static void alloc_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {32, 3, 8, 8, 8}}, {6, {32, 4, 5, 4, 1, 8}}, {5, {16, 3, 12, 8, 4}}, {3, {10, 1, 10}}, {4, {8, 2, 5, 4}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 1, 14);
        case_add(in, case_pick(rng, 8, 200));
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, 40));
        }
    }
}

static void alloc_expect(const MissionInput *in, char *out, size_t size)
{
    int used = 0;
    int at = 0;
    for (int i = 2; i < in->count; i++) {
        int start = (used + 3) / 4 * 4;
        if (start + in->v[i] > in->v[0]) {
            at += snprintf(out + at, size - (size_t)at, "NULL ");
        } else {
            at += snprintf(out + at, size - (size_t)at, "%d ", start);
            used = start + (int)in->v[i];
        }
    }
    snprintf(out + at, size - (size_t)at, "= %d\n", used);
}

/* --- marcas --------------------------------------------------------------------- */

static const VmFile mark_files[] = {
    {"arena.h", "typedef struct {\n"
                "    char *base;\n"
                "    int capacidade;\n"
                "    int usado;\n"
                "} Arena;\n"
                "int arena_marca(Arena *a);\n"
                "void arena_volta(Arena *a, int marca);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"arena.h\"\n"
                "static char area[512];\n"
                "/* > 0: pede esses bytes; 0: marca; -1: volta à marca; -2: marca inválida */\n"
                "int main(void)\n"
                "{\n"
                "    Arena a = {area, 512, 0};\n"
                "    int marca = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x > 0) {\n"
                "            a.usado += x;\n"
                "        } else if (x == 0) {\n"
                "            marca = arena_marca(&a);\n"
                "        } else if (x == -1) {\n"
                "            arena_volta(&a, marca);\n"
                "        } else {\n"
                "            arena_volta(&a, a.usado + 8);\n"
                "            arena_volta(&a, -8);\n"
                "        }\n"
                "        printf(\"%d \", a.usado);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void mark_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {5, 8, 0, 16, 4, -1}}, {4, {3, 8, -2, 4}}, {3, {2, 12, -1}}, {8, {7, 4, 0, 4, 0, 4, -1, -1}}};
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 20);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 2) == 0 ? case_pick(rng, -2, 0) : case_pick(rng, 1, 5) * 4);
        }
    }
}

static void mark_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t shown[MISSION_INPUTS];
    int used = 0, mark = 0;
    for (int i = 1; i < in->count; i++) {
        int x = (int)in->v[i];
        if (x > 0) {
            used += x;
        } else if (x == 0) {
            mark = used;
        } else if (x == -1 && mark <= used) {
            used = mark;
        }
        shown[i - 1] = used;
    }
    case_print(shown, in->count - 1, out, size);
}

/* --- um aluguel só -------------------------------------------------------------- */

static void nodes_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 1, 2, 3}}, {2, {1, 9}}, {6, {5, 1, 2, 3, 4, 5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, i == 3 ? 20 : case_pick(rng, 1, 20), -30, 60);
    }
}

static void nodes_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t back[MISSION_INPUTS];
    int n = (int)in->v[0];
    for (int i = 0; i < n; i++) {
        back[i] = in->v[n - i];
    }
    case_print(back, n, out, size);
}

const MemoryExercise memories_arena[MEMORIES_ARENA] = {
    {
        .mode = MEM_LEARN,
        .why = {"Alocar virou uma soma, e devolver tudo, uma atribuição. O que se perde é devolver um pedaço só: serve "
                "quando muita coisa morre junta, como tudo o que vale por um quadro ou por um turno.",
                "Allocating became an addition, and giving everything back, an assignment. What you lose is giving back "
                "a single piece: it suits things that die together, such as whatever lasts one frame or one turn."},
        .mission = {
            .id = "mem_bump", .concept = CONCEPT_HEAP,
            .title = {"Só avançar", "Only forward"},
            .brief = {"Uma arena é uma região grande e um número que diz quanto já foi usado. Rode com F5 e avance com PgDn "
                      "até o fim, olhando a.usado. O inspetor fica em zero: a região é um vetor estático, e malloc nem aparece.",
                      "An arena is a large region and a number that says how much of it is used. Run with F5 and step with "
                      "PgDn to the end, watching a.usado. The inspector stays at zero: the region is a static array, and "
                      "malloc is not even here."},
            .hint = {"Vá até o último passo. Repare que devolver tudo é uma única atribuição.",
                     "Go to the last step. Notice that giving everything back is a single assignment."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    char *base;\n"
                       "    int capacidade;\n"
                       "    int usado;\n"
                       "} Arena;\n"
                       "\n"
                       "static char area[64]; // a região: nenhum malloc\n"
                       "\n"
                       "void *pede(Arena *a, int bytes)\n"
                       "{\n"
                       "    if (bytes > a->capacidade - a->usado) {\n"
                       "        return NULL; // não cabe\n"
                       "    }\n"
                       "    void *p = a->base + a->usado;\n"
                       "    a->usado += bytes; // alocar é avançar\n"
                       "    return p;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    Arena a = {area, sizeof(area), 0};\n"
                       "    int *x = pede(&a, 2 * sizeof(int));\n"
                       "    int *y = pede(&a, sizeof(int));\n"
                       "    x[0] = 1;\n"
                       "    x[1] = 2;\n"
                       "    *y = 3;\n"
                       "    printf(\"%d %d\\n\", x[0] + x[1] + *y, a.usado);\n"
                       "    a.usado = 0; // devolve tudo de uma vez\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    char *base;\n"
                          "    int capacidade; // capacity\n"
                          "    int usado;      // used\n"
                          "} Arena;\n"
                          "\n"
                          "static char area[64]; // the region: no malloc at all\n"
                          "\n"
                          "void *take(Arena *a, int bytes)\n"
                          "{\n"
                          "    if (bytes > a->capacidade - a->usado) {\n"
                          "        return NULL; // does not fit\n"
                          "    }\n"
                          "    void *p = a->base + a->usado;\n"
                          "    a->usado += bytes; // allocating is moving forward\n"
                          "    return p;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    Arena a = {area, sizeof(area), 0};\n"
                          "    int *x = take(&a, 2 * sizeof(int));\n"
                          "    int *y = take(&a, sizeof(int));\n"
                          "    x[0] = 1;\n"
                          "    x[1] = 2;\n"
                          "    *y = 3;\n"
                          "    printf(\"%d %d\\n\", x[0] + x[1] + *y, a.usado);\n"
                          "    a.usado = 0; // gives everything back at once\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"0 + 5 = 5; 8 + 4 = 12; 12 + 1 = 13; 16 + 8 = 24. Foram pedidos 18 bytes, e 6 viraram enchimento. "
                "Alinhar custa espaço, mas um int fora do múltiplo certo é comportamento indefinido.",
                "0 + 5 = 5; 8 + 4 = 12; 12 + 1 = 13; 16 + 8 = 24. 18 bytes were asked for, and 6 became filler. "
                "Alignment costs space, but an int off its proper multiple is undefined behavior."},
        .mission = {
            .id = "mem_padding", .concept = CONCEPT_HEAP,
            .title = {"Bytes de enchimento", "Filler bytes"},
            .brief = {"Esta arena começa cada pedaço num múltiplo de 4, para que um int possa morar ali. Sem rodar: que número "
                      "o programa mostra?",
                      "This arena starts each piece at a multiple of 4, so that an int can live there. Without running it: "
                      "what number does the program print?"},
            .hint = {"Arredonde usado para cima antes de cada pedido e só então some: 0 + 5, depois 8 + 4...",
                     "Round usado up before each request and only then add: 0 + 5, then 8 + 4..."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int usado = 0;\n"
                       "\n"
                       "int pede(int bytes)\n"
                       "{\n"
                       "    int inicio = (usado + 3) / 4 * 4;\n"
                       "    usado = inicio + bytes;\n"
                       "    return inicio;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    pede(5);\n"
                       "    pede(4);\n"
                       "    pede(1);\n"
                       "    pede(8);\n"
                       "    printf(\"%d\\n\", usado);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int usado = 0; // used\n"
                          "\n"
                          "int take(int bytes)\n"
                          "{\n"
                          "    int start = (usado + 3) / 4 * 4;\n"
                          "    usado = start + bytes;\n"
                          "    return start;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    take(5);\n"
                          "    take(4);\n"
                          "    take(1);\n"
                          "    take(8);\n"
                          "    printf(\"%d\\n\", usado);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Três passos: alinhar, conferir, avançar. Não há busca, então o custo é o mesmo com dez ou com dez mil "
                "pedaços. Para guardar qualquer tipo num compilador real, alinhe por _Alignof(max_align_t) e garanta que "
                "a própria região também esteja alinhada.",
                "Three steps: align, check, move forward. There is no search, so the cost is the same with ten or ten "
                "thousand pieces. To hold any type on a real compiler, align to _Alignof(max_align_t) and make sure the "
                "region itself is aligned too."},
        .mission = {
            .id = "mem_arena_alloc", .concept = CONCEPT_HEAP,
            .title = {"Arena Allocator", "Arena Allocator"},
            .brief = {"Escreva arena_alloc(a, bytes). Cada pedaço começa num múltiplo de 4, contado a partir de base. Se não "
                      "couber até capacidade, devolva NULL e deixe usado como estava. A Arena tem base, capacidade e usado.\n"
                      "A prova mostra onde cada pedaço começou.",
                      "Write arena_alloc(a, bytes). Each piece starts at a multiple of 4, counted from base. If it does not "
                      "fit within capacidade, return NULL and leave usado as it was. The Arena has base, capacidade and usado.\n"
                      "The trial prints where each piece started."},
            .hint = {"int inicio = (a->usado + 3) / 4 * 4; confira inicio + bytes contra a->capacidade antes de mudar "
                     "a->usado.",
                     "int start = (a->usado + 3) / 4 * 4; check start + bytes against a->capacidade before changing a->usado."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"arena.h\"\n"
                       "\n"
                       "void *arena_alloc(Arena *a, int bytes)\n"
                       "{\n"
                       "    // 1. alinhe o início em 4\n"
                       "    // 2. confira se cabe\n"
                       "    // 3. avance e devolva o endereço\n"
                       "    return NULL;\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"arena.h\"\n"
                          "\n"
                          "void *arena_alloc(Arena *a, int bytes)\n"
                          "{\n"
                          "    // 1. align the start to 4\n"
                          "    // 2. check that it fits\n"
                          "    // 3. move forward and return the address\n"
                          "    return NULL;\n"
                          "}\n",
            .function = "arena_alloc",
            FILES(alloc_files),
            .make = alloc_make, .expect = alloc_expect,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Com marcas, a arena devolve por etapas, da última para a primeira, como a pilha de chamadas. Serve para "
                "rascunho: marque, trabalhe, volte. Os endereços entregues depois da marca morrem, e nenhum aviso "
                "aparece num computador comum.",
                "With marks, the arena gives memory back in stages, last to first, like the call stack. It suits scratch "
                "work: mark, work, go back. The addresses handed out after the mark are dead, and no warning appears on "
                "an ordinary computer."},
        .mission = {
            .id = "mem_marks", .concept = CONCEPT_HEAP,
            .title = {"Marcas no caminho", "Marks along the way"},
            .brief = {"Escreva arena_marca(a), que devolve onde a arena está, e arena_volta(a, marca), que descarta tudo o que "
                      "veio depois da marca. Uma marca negativa ou à frente do uso atual não muda nada. A prova mostra usado a "
                      "cada passo.",
                      "Write arena_marca(a), which returns where the arena is, and arena_volta(a, marca), which discards "
                      "everything that came after the mark. A mark that is negative or ahead of the current use changes "
                      "nothing. The trial prints usado at each step."},
            .hint = {"A marca é o próprio usado. Em arena_volta: if (marca >= 0 && marca <= a->usado) { a->usado = marca; }",
                     "The mark is usado itself. In arena_volta: if (marca >= 0 && marca <= a->usado) { a->usado = marca; }"},
            .starter = "#include \"arena.h\"\n"
                       "\n"
                       "int arena_marca(Arena *a)\n"
                       "{\n"
                       "    // devolva a posição atual\n"
                       "    return 0;\n"
                       "}\n"
                       "\n"
                       "void arena_volta(Arena *a, int marca)\n"
                       "{\n"
                       "    // volte, se a marca for válida\n"
                       "}\n",
            .starter_en = "#include \"arena.h\"\n"
                          "\n"
                          "int arena_marca(Arena *a)\n"
                          "{\n"
                          "    // return the current position\n"
                          "    return 0;\n"
                          "}\n"
                          "\n"
                          "void arena_volta(Arena *a, int marca)\n"
                          "{\n"
                          "    // go back, if the mark is valid\n"
                          "}\n",
            .function = "arena_volta",
            FILES(mark_files),
            .make = mark_make, .expect = mark_expect,
        },
    },
    {
        .mode = MEM_OPTIMIZE,
        .max_requests = 1,
        .why = {"Um pedido, um free, e os nós ficam vizinhos, o que costuma ajudar o cache. Em troca, não dá para "
                "devolver um nó no meio do caminho. Se eles nascem e morrem em momentos diferentes, malloc por nó ou um "
                "pool servem melhor.",
                "One request, one free, and the nodes sit side by side, which tends to help the cache. In exchange, you "
                "cannot give back one node along the way. If they are born and die at different times, a malloc per node "
                "or a pool suits better."},
        .mission = {
            .id = "mem_one_lease", .concept = CONCEPT_HEAP,
            .title = {"Um aluguel só", "A single lease"},
            .brief = {"O programa monta uma lista e a mostra do último ao primeiro. Está certo, mas cada nó é um malloc e um "
                      "free. Todos os nós morrem juntos: tire-os de uma região só. Use no máximo 1 pedido ao heap.\n"
                      "Entrada 3 1 2 3 → 3 2 1",
                      "The program builds a list and prints it from last to first. It is right, but each node is one malloc "
                      "and one free. All the nodes die together: take them from a single region. Use at most 1 request to the "
                      "heap.\n"
                      "Input 3 1 2 3 → 3 2 1"},
            .hint = {"Peça n * sizeof(struct No) de uma vez. O nó i é &nos[i], e no fim basta um free(nos).",
                     "Ask for n * sizeof(struct Node) at once. Node i is &nodes[i], and at the end a single free(nodes) is "
                     "enough."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "struct No {\n"
                       "    int valor;\n"
                       "    struct No *prox;\n"
                       "};\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    struct No *lista = NULL;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        struct No *novo = malloc(sizeof(struct No));\n"
                       "        if (novo == NULL) {\n"
                       "            return 1;\n"
                       "        }\n"
                       "        novo->valor = ler();\n"
                       "        novo->prox = lista;\n"
                       "        lista = novo;\n"
                       "    }\n"
                       "    for (struct No *p = lista; p != NULL; p = p->prox) {\n"
                       "        printf(\"%d \", p->valor);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    while (lista != NULL) {\n"
                       "        struct No *prox = lista->prox;\n"
                       "        free(lista);\n"
                       "        lista = prox;\n"
                       "    }\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "struct Node {\n"
                          "    int value;\n"
                          "    struct Node *next;\n"
                          "};\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    struct Node *list = NULL;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        struct Node *fresh = malloc(sizeof(struct Node));\n"
                          "        if (fresh == NULL) {\n"
                          "            return 1;\n"
                          "        }\n"
                          "        fresh->value = ler();\n"
                          "        fresh->next = list;\n"
                          "        list = fresh;\n"
                          "    }\n"
                          "    for (struct Node *p = list; p != NULL; p = p->next) {\n"
                          "        printf(\"%d \", p->value);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    while (list != NULL) {\n"
                          "        struct Node *next = list->next;\n"
                          "        free(list);\n"
                          "        list = next;\n"
                          "    }\n"
                          "    return 0;\n"
                          "}\n",
            .make = nodes_make, .expect = nodes_expect,
        },
    },
};
