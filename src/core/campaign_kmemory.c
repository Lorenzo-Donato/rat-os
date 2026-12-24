/* Act 11, on memory: the map, the pages and the heap of the RatKernel.
 * Like the rest of the act, what passes here is compiled for QEMU as it is
 * (see src/kernel). The heap has the headers and the rules of chapter 16 of
 * the Rat Memories. */
#include "core/campaign_parts.h"
#include "core/kernel_memory.h"

/* --- paginas ------------------------------------------------------------------ */

static const VmFile paginas_files[] = {
    {"memoria.h", "#pragma once\n"
                  "#include <stdint.h>\n"
                  "typedef struct {\n"
                  "    uint32_t inicio;\n"
                  "    uint32_t tamanho;\n"
                  "    uint32_t tipo;\n"
                  "} Regiao;\n"
                  "enum { LIVRE = 1, PAGINA = 4096 };\n"
                  "int paginas(const Regiao *regioes, int n);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"memoria.h\"\n"
                "int main(void) {\n"
                "    Regiao r[7];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        r[i].inicio = ler();\n"
                "        r[i].tamanho = ler();\n"
                "        r[i].tipo = ler();\n"
                "    }\n"
                "    printf(\"%d\\n\", paginas(r, n));\n"
                "    return 0;\n"
                "}\n"},
};

static void paginas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {2, 0x100000, 8192, 1, 0x200000, 4096, 2}}, {4, {1, 6144, 8192, 1}}, {4, {1, 5000, 100, 1}},
        {7, {2, 0, 654336, 1, 654336, 1024, 2}},        {1, {0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 1, 6);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 4000) * 512);
        case_add(in, case_pick(rng, 1, 200) * 512);
        case_add(in, case_pick(rng, 1, 3) == 3 ? 2 : REGION_FREE);
    }
}

static void paginas_expect(const MissionInput *in, char *out, size_t size)
{
    memory_pages(in, PAGES_RIGHT, out, size);
}

/* --- quadro ------------------------------------------------------------------- */

static const VmFile quadro_files[] = {
    {"memoria.h", "#pragma once\n"
                  "#include <stdint.h>\n"
                  "int quadro(uint8_t *mapa, int total);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"memoria.h\"\n"
                "int main(void) {\n"
                "    uint8_t mapa[6] = {0};\n"
                "    int total = ler();\n"
                "    int usadas = ler();\n"
                "    for (int i = 0; i < usadas; i++) {\n"
                "        int p = ler();\n"
                "        mapa[p / 8] |= 1 << p % 8;\n"
                "    }\n"
                "    int a = quadro(mapa, total);\n"
                "    int b = quadro(mapa, total);\n"
                "    int c = quadro(mapa, total);\n"
                "    printf(\"%d %d %d\\nMapa:\", a, b, c);\n"
                "    for (int i = 0; i < (total + 7) / 8; i++) { printf(\" %02X\", mapa[i]); }\n"
                "    putchar('\\n');\n"
                "    return 0;\n"
                "}\n"},
};

static void quadro_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {16, 3, 0, 1, 3}}, {6, {4, 4, 0, 1, 2, 3}}, {8, {12, 6, 0, 1, 2, 3, 4, 5}}, {2, {1, 0}}, {5, {10, 3, 0, 7, 8}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int total = case_pick(rng, 1, 40);
    int used = case_pick(rng, 0, total < 20 ? total : 20);
    case_add(in, total);
    case_add(in, used);
    for (int k = 0; k < used; k++) {
        case_add(in, k < used / 2 ? k : case_pick(rng, 0, total - 1));
    }
}

static void quadro_expect(const MissionInput *in, char *out, size_t size)
{
    memory_frames(in, FRAME_RIGHT, out, size);
}

/* --- kmalloc ------------------------------------------------------------------ */

static const VmFile kmalloc_files[] = {
    {"memoria.h", "#pragma once\n"
                  "typedef struct {\n"
                  "    int tamanho;\n"
                  "    int livre;\n"
                  "} Cabecalho;\n"
                  "void *kmalloc(Cabecalho *primeiro, char *fim, int bytes);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"memoria.h\"\n"
                "static int heap[32];\n"
                "static void mostra(Cabecalho *c, char *fim) {\n"
                "    while ((char *)c < fim) {\n"
                "        printf(\"%d%c\", c->tamanho, c->livre ? 'L' : 'U');\n"
                "        c = (Cabecalho *)((char *)(c + 1) + c->tamanho);\n"
                "        if ((char *)c < fim) { putchar(' '); }\n"
                "    }\n"
                "    putchar('\\n');\n"
                "}\n"
                "int main(void) {\n"
                "    Cabecalho *primeiro = (Cabecalho *)heap;\n"
                "    char *fim = (char *)heap + sizeof heap;\n"
                "    void *p[24];\n"
                "    int pedidos = 0;\n"
                "    int n = ler();\n"
                "    primeiro->tamanho = sizeof heap - 8;\n"
                "    primeiro->livre = 1;\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x < 0) {\n"
                "            if (p[-x - 1] != 0) { ((Cabecalho *)p[-x - 1] - 1)->livre = 1; }\n"
                "            continue;\n"
                "        }\n"
                "        void *q = kmalloc(primeiro, fim, x);\n"
                "        p[pedidos++] = q;\n"
                "        if (q == 0) { printf(\"%d: NULL\\n\", x); }\n"
                "        else { printf(\"%d: byte %d\\n\", x, (int)((char *)q - (char *)heap)); }\n"
                "    }\n"
                "    mostra(primeiro, fim);\n"
                "    return 0;\n"
                "}\n"},
};

static void kmalloc_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {3, {2, 16, 24}}, {4, {3, 10, 5, 8}}, {6, {5, 32, 16, -1, 16, 8}}, {4, {3, 104, 1, 8}}, {3, {2, 200, 120}}, {5, {4, 24, 8, -1, 16}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 2, 7);
    int asked = 0;
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        bool give = asked > 0 && case_pick(rng, 0, 2) == 0;
        case_add(in, give ? -case_pick(rng, 1, asked) : case_pick(rng, 1, 48));
        asked += !give;
    }
}

static void kmalloc_expect(const MissionInput *in, char *out, size_t size)
{
    memory_take_blocks(in, TAKE_RIGHT, out, size);
}

/* --- kfree -------------------------------------------------------------------- */

static const VmFile kfree_files[] = {
    {"memoria.h", "#pragma once\n"
                  "typedef struct {\n"
                  "    int tamanho;\n"
                  "    int livre;\n"
                  "} Cabecalho;\n"
                  "void kfree(Cabecalho *primeiro, char *fim, void *p);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"memoria.h\"\n"
                "static int heap[32];\n"
                "static void mostra(Cabecalho *c, char *fim) {\n"
                "    while ((char *)c < fim) {\n"
                "        printf(\"%d%c\", c->tamanho, c->livre ? 'L' : 'U');\n"
                "        c = (Cabecalho *)((char *)(c + 1) + c->tamanho);\n"
                "        if ((char *)c < fim) { putchar(' '); }\n"
                "    }\n"
                "    putchar('\\n');\n"
                "}\n"
                "int main(void) {\n"
                "    Cabecalho *primeiro = (Cabecalho *)heap;\n"
                "    char *fim = (char *)heap + sizeof heap;\n"
                "    void *p[8] = {0};\n"
                "    Cabecalho *c = primeiro;\n"
                "    int blocos = ler();\n"
                "    int devolver = ler();\n"
                "    for (int i = 1; i <= blocos; i++) {\n"
                "        c->tamanho = ler();\n"
                "        c->livre = 0;\n"
                "        p[i] = c + 1;\n"
                "        c = (Cabecalho *)((char *)(c + 1) + c->tamanho);\n"
                "    }\n"
                "    c->tamanho = (int)(fim - (char *)(c + 1));\n"
                "    c->livre = 1;\n"
                "    for (int i = 0; i < devolver; i++) {\n"
                "        kfree(primeiro, fim, p[ler()]);\n"
                "        mostra(primeiro, fim);\n"
                "    }\n"
                "    return 0;\n"
                "}\n"},
};

static void kfree_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {3, 1, 16, 8, 24, 3}}, {7, {3, 2, 16, 8, 24, 1, 2}}, {8, {3, 3, 8, 8, 8, 1, 3, 2}}, {5, {2, 1, 16, 8, 0}}, {5, {1, 2, 24, 1, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 2, 4);
    int order[4];
    case_add(in, n);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        order[k] = k + 1;
        case_add(in, case_pick(rng, 1, 2) * 8);
    }
    for (int k = n - 1; k >= 0; k--) { /* each block once, in any order */
        int other = case_pick(rng, 0, k);
        case_add(in, order[other]);
        order[other] = order[k];
    }
}

static void kfree_expect(const MissionInput *in, char *out, size_t size)
{
    memory_give_blocks(in, GIVE_RIGHT, out, size);
}

const Mission kmemory_missions[KMEMORY_MISSIONS] = {
    {
        .id = "paginas", .act = 11, .concept = CONCEPT_ALGORITHMS,
        .title = {"Páginas livres", "Free pages"},
        .brief = {"Peça 9. O Multiboot descreve a memória em regiões, e o kernel a divide em páginas de PAGINA bytes. Conte "
                  "as páginas inteiras das regiões de tipo LIVRE. Uma página começa num múltiplo de PAGINA.",
                  "Part 9. Multiboot describes memory in regions, and the kernel divides it into pages of PAGINA bytes. "
                  "Count the whole pages in regions of type LIVRE. A page starts at a multiple of PAGINA."},
        .hint = {"A primeira página é inicio / PAGINA para cima: (inicio + PAGINA - 1) / PAGINA. A que já não cabe é "
                 "(inicio + tamanho) / PAGINA, para baixo. A diferença só conta se for positiva.",
                 "The first page is inicio / PAGINA rounded up: (inicio + PAGINA - 1) / PAGINA. The one that no longer fits "
                 "is (inicio + tamanho) / PAGINA, down. The difference only counts if positive."},
        .starter = "#include \"memoria.h\"\n"
                   "\n"
                   "int paginas(const Regiao *regioes, int n) {\n"
                   "    int soma = 0;\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        if (regioes[i].tipo == LIVRE) {\n"
                   "            // E se inicio cai no meio da página?\n"
                   "            soma += regioes[i].tamanho / PAGINA;\n"
                   "        }\n"
                   "    }\n"
                   "    return soma;\n"
                   "}\n",
        .starter_en = "#include \"memoria.h\"\n"
                      "\n"
                      "int paginas(const Regiao *regions, int n) {\n"
                      "    int sum = 0;\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        if (regions[i].tipo == LIVRE) {\n"
                      "            // What if inicio is inside a page?\n"
                      "            sum += regions[i].tamanho / PAGINA;\n"
                      "        }\n"
                      "    }\n"
                      "    return sum;\n"
                      "}\n",
        FILES(paginas_files),
        .make = paginas_make, .expect = paginas_expect, .need = NEED_FREESTANDING, .par = 100,
    },
    {
        .id = "quadro", .act = 11, .concept = CONCEPT_BITS,
        .title = {"Um bit por página", "One bit per page"},
        .brief = {"Peça 10. Um bit por página diz se ela está em uso: a página i é o bit i % 8 de mapa[i / 8]. Ache a primeira "
                  "com o bit 0, acenda-o e devolva o número dela. Se as total páginas estão em uso, devolva -1.",
                  "Part 10. One bit per page tells if it is in use: page i is bit i % 8 of mapa[i / 8]. Find the first with "
                  "bit 0, light it and return its number. If all total pages are in use, return -1."},
        .hint = {"Ler: mapa[i / 8] >> i % 8 & 1. Acender: mapa[i / 8] |= 1 << i % 8.",
                 "To read: mapa[i / 8] >> i % 8 & 1. To light: mapa[i / 8] |= 1 << i % 8."},
        .starter = "#include \"memoria.h\"\n"
                   "\n"
                   "int quadro(uint8_t *mapa, int total) {\n"
                   "    for (int i = 0; i < total; i++) {\n"
                   "        if ((mapa[i / 8] >> i % 8 & 1) == 0) {\n"
                   "            // Quem vier depois sabe que é sua?\n"
                   "            return i;\n"
                   "        }\n"
                   "    }\n"
                   "    return -1;\n"
                   "}\n",
        .starter_en = "#include \"memoria.h\"\n"
                      "\n"
                      "int quadro(uint8_t *mapa, int total) {\n"
                      "    for (int i = 0; i < total; i++) {\n"
                      "        if ((mapa[i / 8] >> i % 8 & 1) == 0) {\n"
                      "            // Will the next one know it is taken?\n"
                      "            return i;\n"
                      "        }\n"
                      "    }\n"
                      "    return -1;\n"
                      "}\n",
        FILES(quadro_files),
        .make = quadro_make, .expect = quadro_expect, .need = NEED_FREESTANDING, .par = 500,
    },
    {
        .id = "kmalloc", .act = 11, .concept = CONCEPT_HEAP,
        .title = {"kmalloc", "kmalloc"},
        .brief = {"Peça 11. Uma página é grande demais para um texto. Os blocos vão de primeiro até fim, cada um depois do seu "
                  "Cabecalho de 8 bytes. Arredonde bytes para 8, use o primeiro livre em que caiba e, se sobrarem 16 ou "
                  "mais, corte. Sem lugar, devolva 0.",
                  "Part 11. A page is too big for a text. The blocks go from primeiro to fim, each after its 8-byte "
                  "Cabecalho. Round bytes up to 8, use the first free one that fits and, if 16 or more are left, cut. With "
                  "no room, return 0."},
        .hint = {"É o meu_malloc do capítulo 16 do Rat Memories. O próximo cabeçalho é (Cabecalho *)((char *)(c + 1) + "
                 "c->tamanho). Ao cortar, a sobra vira um bloco livre de sobra - 8 bytes.",
                 "It is meu_malloc from chapter 16 of the Rat Memories. The next header is (Cabecalho *)((char *)(c + 1) + "
                 "c->tamanho). When cutting, the rest becomes a free block of rest - 8 bytes."},
        .starter = "#include \"memoria.h\"\n"
                   "\n"
                   "void *kmalloc(Cabecalho *primeiro, char *fim,\n"
                   "              int bytes) {\n"
                   "    Cabecalho *c = primeiro;\n"
                   "    while ((char *)c < fim) {\n"
                   "        // Serve? Corte a sobra e devolva c + 1.\n"
                   "        c = (Cabecalho *)((char *)(c + 1)\n"
                   "                          + c->tamanho);\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include \"memoria.h\"\n"
                      "\n"
                      "void *kmalloc(Cabecalho *first, char *end,\n"
                      "              int bytes) {\n"
                      "    Cabecalho *c = first;\n"
                      "    while ((char *)c < end) {\n"
                      "        // Will it do? Cut the rest, return c + 1.\n"
                      "        c = (Cabecalho *)((char *)(c + 1)\n"
                      "                          + c->tamanho);\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        FILES(kmalloc_files),
        .make = kmalloc_make, .expect = kmalloc_expect, .need = NEED_FREESTANDING, .par = 300,
    },
    {
        .id = "kfree", .act = 11, .concept = CONCEPT_HEAP,
        .title = {"kfree", "kfree"},
        .brief = {"Peça 12. O kernel nunca termina, então o que ele não devolve se perde para sempre. Marque o bloco de p como "
                  "livre e junte os livres vizinhos, dos dois lados. O que some deixa também os 8 bytes do cabeçalho. Se p é "
                  "0, nada.",
                  "Part 12. The kernel never ends, so what it does not give back is lost forever. Mark the block of p as free "
                  "and join free neighbors, on both sides. The one that goes away also leaves the 8 bytes of its header. If "
                  "p is 0, nothing."},
        .hint = {"O cabeçalho de p é (Cabecalho *)p - 1. Para juntar, percorra tudo: enquanto um livre tiver um vizinho livre "
                 "antes de fim, some 8 + o tamanho do vizinho, e só então avance.",
                 "The header of p is (Cabecalho *)p - 1. To join, walk through it all: while a free one has a free neighbor "
                 "before fim, add 8 + the neighbor's size, and only then move on."},
        .starter = "#include \"memoria.h\"\n"
                   "\n"
                   "void kfree(Cabecalho *primeiro, char *fim,\n"
                   "           void *p) {\n"
                   "    if (p == 0) {\n"
                   "        return;\n"
                   "    }\n"
                   "    ((Cabecalho *)p - 1)->livre = 1;\n"
                   "    // E os vizinhos livres?\n"
                   "}\n",
        .starter_en = "#include \"memoria.h\"\n"
                      "\n"
                      "void kfree(Cabecalho *first, char *end,\n"
                      "           void *p) {\n"
                      "    if (p == 0) {\n"
                      "        return;\n"
                      "    }\n"
                      "    ((Cabecalho *)p - 1)->livre = 1;\n"
                      "    // What about the free neighbors?\n"
                      "}\n",
        FILES(kfree_files),
        .make = kfree_make, .expect = kfree_expect, .need = NEED_FREESTANDING, .par = 700,
    },
};
