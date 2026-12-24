/* What tries the exercises of The Architect. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/code_text.h"
#include "memories/trials.h"

enum { HEAP_BYTES = 256, HEADER = 8, SMALLEST = 8 };

/* The heap the player's functions must build, block after block. */
typedef struct {
    int size[HEAP_BYTES / (HEADER + SMALLEST)];
    bool open[HEAP_BYTES / (HEADER + SMALLEST)];
    int count;
} Heap;

static int rounded(int bytes)
{
    return (bytes + 7) / 8 * 8;
}

static int offset_of(const Heap *h, int block)
{
    int at = HEADER;
    for (int i = 0; i < block; i++) {
        at += h->size[i] + HEADER;
    }
    return at;
}

/* First fit, splitting when the rest can be a block. Its index, or -1. */
static int heap_take(Heap *h, int bytes)
{
    const int size = rounded(bytes);
    for (int i = 0; i < h->count; i++) {
        const int rest = h->size[i] - size;
        if (!h->open[i] || rest < 0) {
            continue;
        }
        h->open[i] = false;
        if (rest >= HEADER + SMALLEST) {
            for (int k = h->count++; k > i + 1; k--) {
                h->size[k] = h->size[k - 1];
                h->open[k] = h->open[k - 1];
            }
            h->size[i] = size;
            h->size[i + 1] = rest - HEADER;
            h->open[i + 1] = true;
        }
        return i;
    }
    return -1;
}

/* --- o cabeçalho ------------------------------------------------------------------------- */

const VmFile trial_header_files[2] = {
    {"heap.h", "/* " TWO("a região: 256 bytes, tomados por blocos vizinhos", "the region: 256 bytes, filled with neighboring blocks") " */\n"
               "extern int heap[64];\n"
               "\n"
               "/* " TWO("vem antes de cada bloco", "comes before each block") " */\n"
               "typedef struct {\n"
               "    int tamanho; /* " TWO("bytes para quem pediu, sem contar o cabeçalho", "bytes for whoever asked, header not counted") " */\n"
               "    int livre;\n"
               "} Cabecalho;\n"
               "\n"
               "int arredonda(int bytes);\n"
               "Cabecalho *cabecalho(void *p);\n"
               "Cabecalho *vizinho(Cabecalho *c);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"heap.h\"\n"
                "int heap[64];\n"
                "int main(void)\n"
                "{\n"
                "    Cabecalho *c = (Cabecalho *)heap;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int bytes = arredonda(ler());\n"
                "        printf(\"%d \", bytes);\n"
                "        if (bytes < 8 || bytes > 24) {\n"
                "            printf(\"?\\n\");\n"
                "            return 0;\n"
                "        }\n"
                "        c->tamanho = bytes;\n"
                "        c->livre = 0;\n"
                "        void *p = c + 1;\n"
                "        if (cabecalho(p) != c) {\n"
                "            printf(\"cabecalho errado\\n\");\n"
                "            return 0;\n"
                "        }\n"
                "        c = vizinho(c);\n"
                "        printf(\"%d \", (int)((char *)c - (char *)heap));\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_header_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 5, 8}}, {2, {1, 1}}, {4, {3, 9, 16, 17}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 7), 1, 24);
    }
}

void trial_header_expect(const MissionInput *in, char *out, size_t size)
{
    int at = 0, end = 0;
    for (int i = 1; i < in->count; i++) {
        const int bytes = rounded((int)in->v[i]);
        end += HEADER + bytes;
        at += snprintf(out + at, size - (size_t)at, "%d %d ", bytes, end);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- meu_malloc ---------------------------------------------------------------------------- */

const VmFile trial_malloc_files[2] = {
    {"heap.h", "/* " TWO("a região: 256 bytes, tomados por blocos vizinhos", "the region: 256 bytes, filled with neighboring blocks") " */\n"
               "extern int heap[64];\n"
               "\n"
               "/* " TWO("vem antes de cada bloco", "comes before each block") " */\n"
               "typedef struct {\n"
               "    int tamanho; /* " TWO("bytes para quem pediu, sem contar o cabeçalho", "bytes for whoever asked, header not counted") " */\n"
               "    int livre;\n"
               "} Cabecalho;\n"
               "\n"
               "void *meu_malloc(int bytes);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include <string.h>\n"
                "#include \"heap.h\"\n"
                "int heap[64];\n"
                "/* " TWO("n > 0: pede n bytes; -k: marca como livre o que o k-ésimo pedido recebeu", "n > 0: asks for n bytes; -k: marks as free what request number k got") " */\n"
                "int main(void)\n"
                "{\n"
                "    char *dado[24];\n"
                "    Cabecalho *c = (Cabecalho *)heap;\n"
                "    c->tamanho = 256 - (int)sizeof(Cabecalho);\n"
                "    c->livre = 1;\n"
                "    int pedidos = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x > 0) {\n"
                "            char *p = meu_malloc(x);\n"
                "            dado[pedidos] = p;\n"
                "            pedidos++;\n"
                "            if (p == NULL) {\n"
                "                printf(\"NULL \");\n"
                "            } else {\n"
                "                printf(\"%d \", (int)(p - (char *)heap));\n"
                "                memset(p, 85, x);\n"
                "            }\n"
                "        } else if (-x <= pedidos && dado[-x - 1] != NULL) {\n"
                "            c = (Cabecalho *)(dado[-x - 1] - sizeof(Cabecalho));\n"
                "            c->livre = 1;\n"
                "        }\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_malloc_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 16, 5, 32}}, {6, {5, 32, 16, -1, 8, 8}}, {5, {4, 24, 8, -1, 16}}, {4, {3, 248, 1, 1}},
                                  {3, {2, 249, 240}}, {5, {4, 200, 24, 8, 8}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 3, 22);
        int asked = 0;
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            if (asked > 1 && case_pick(rng, 0, 2) == 0) {
                case_add(in, -case_pick(rng, 1, asked));
            } else {
                case_add(in, case_pick(rng, 1, 64));
                asked++;
            }
        }
    }
}

void trial_malloc_expect(const MissionInput *in, char *out, size_t size)
{
    Heap h = {{HEAP_BYTES - HEADER}, {true}, 1};
    int given[MISSION_INPUTS];
    int asked = 0, at = 0;
    for (int i = 1; i < in->count; i++) {
        const int x = (int)in->v[i];
        if (x > 0) {
            const int block = heap_take(&h, x);
            given[asked] = block < 0 ? -1 : offset_of(&h, block);
            at += block < 0 ? snprintf(out + at, size - (size_t)at, "NULL ")
                            : snprintf(out + at, size - (size_t)at, "%d ", given[asked]);
            asked++;
            continue;
        }
        for (int k = 0; -x <= asked && k < h.count; k++) {
            h.open[k] = h.open[k] || offset_of(&h, k) == given[-x - 1];
        }
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- meu_free --------------------------------------------------------------------------------- */

const VmFile trial_free_files[2] = {
    {"heap.h", "/* " TWO("a região: 256 bytes, tomados por blocos vizinhos", "the region: 256 bytes, filled with neighboring blocks") " */\n"
               "extern int heap[64];\n"
               "\n"
               "/* " TWO("vem antes de cada bloco", "comes before each block") " */\n"
               "typedef struct {\n"
               "    int tamanho; /* " TWO("bytes para quem pediu, sem contar o cabeçalho", "bytes for whoever asked, header not counted") " */\n"
               "    int livre;\n"
               "} Cabecalho;\n"
               "\n"
               "void meu_free(void *p);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"heap.h\"\n"
                "int heap[64];\n"
                "static char *dado[8];\n"
                "/* " TWO("os tamanhos de n blocos em uso, que tomam a região, e a ordem das devoluções", "the sizes of n blocks in use, which fill the region, and the order they are freed") " */\n"
                "int main(void)\n"
                "{\n"
                "    Cabecalho *c = (Cabecalho *)heap;\n"
                "    int n = ler();\n"
                "    int resta = 256;\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        c->tamanho = ler();\n"
                "        c->livre = 0;\n"
                "        dado[i] = (char *)(c + 1);\n"
                "        resta -= c->tamanho + (int)sizeof(Cabecalho);\n"
                "        c = (Cabecalho *)((char *)c + sizeof(Cabecalho) + c->tamanho);\n"
                "    }\n"
                "    c->tamanho = resta - (int)sizeof(Cabecalho);\n"
                "    c->livre = 0;\n"
                "    meu_free(NULL);\n"
                "    int devolucoes = ler();\n"
                "    for (int i = 0; i < devolucoes; i++) {\n"
                "        meu_free(dado[ler()]);\n"
                "        int byte = 0;\n"
                "        while (byte < 256) {\n"
                "            c = (Cabecalho *)((char *)heap + byte);\n"
                "            printf(\"%d%c \", c->tamanho, c->livre ? 'L' : 'U');\n"
                "            byte += c->tamanho + (int)sizeof(Cabecalho);\n"
                "            if (c->tamanho < 0) {\n"
                "                return 0;\n"
                "            }\n"
                "        }\n"
                "        printf(\"\\n\");\n"
                "    }\n"
                "    return 0;\n"
                "}\n"},
};

enum { FREE_BLOCKS = 6 };

void trial_free_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {2, 16, 24, 2, 0, 1}}, {6, {2, 16, 24, 2, 1, 0}}, {8, {3, 8, 8, 8, 3, 0, 2, 1}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = case_pick(rng, 2, FREE_BLOCKS);
    int order[FREE_BLOCKS];
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 1, 3) * 8);
        order[k] = k;
    }
    for (int k = n - 1; k > 0; k--) {
        const int other = case_pick(rng, 0, k);
        const int kept = order[k];
        order[k] = order[other];
        order[other] = kept;
    }
    const int back = case_pick(rng, 1, n);
    case_add(in, back);
    for (int k = 0; k < back; k++) {
        case_add(in, order[k]);
    }
}

void trial_free_expect(const MissionInput *in, char *out, size_t size)
{
    int sizes[FREE_BLOCKS + 1];
    bool open[FREE_BLOCKS + 1] = {false};
    const int n = (int)in->v[0];
    int at = 0, rest = HEAP_BYTES - HEADER;
    for (int k = 0; k < n; k++) {
        sizes[k] = (int)in->v[1 + k];
        rest -= sizes[k] + HEADER;
    }
    sizes[n] = rest; /* in use to the end */
    for (int i = n + 2; i < in->count; i++) {
        open[in->v[i]] = true;
        for (int k = 0; k <= n; k++) {
            int bytes = sizes[k];
            const bool is_open = open[k];
            while (is_open && open[k + 1]) { /* the last one never is */
                bytes += HEADER + sizes[++k];
            }
            at += snprintf(out + at, size - (size_t)at, "%d%c ", bytes, is_open ? 'L' : 'U');
        }
        at += snprintf(out + at, size - (size_t)at, "\n");
    }
}

/* --- meu_realloc -------------------------------------------------------------------------------- */

const VmFile trial_realloc_files[2] = {
    {"heap.h", "/* " TWO("a região: 256 bytes, tomados por blocos vizinhos", "the region: 256 bytes, filled with neighboring blocks") " */\n"
               "extern int heap[64];\n"
               "\n"
               "/* " TWO("vem antes de cada bloco", "comes before each block") " */\n"
               "typedef struct {\n"
               "    int tamanho; /* " TWO("bytes para quem pediu, sem contar o cabeçalho", "bytes for whoever asked, header not counted") " */\n"
               "    int livre;\n"
               "} Cabecalho;\n"
               "\n"
               "void *meu_malloc(int bytes);\n"
               "void meu_free(void *p);\n"
               "void *meu_realloc(void *p, int bytes);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"heap.h\"\n"
                "int heap[64];\n"
                "void *meu_malloc(int bytes)\n"
                "{\n"
                "    int tamanho = (bytes + 7) / 8 * 8;\n"
                "    int byte = 0;\n"
                "    while (byte < 256) {\n"
                "        Cabecalho *c = (Cabecalho *)((char *)heap + byte);\n"
                "        int sobra = c->tamanho - tamanho;\n"
                "        if (c->livre && sobra >= 0) {\n"
                "            if (sobra >= 16) {\n"
                "                Cabecalho *resto = (Cabecalho *)((char *)c + 8 + tamanho);\n"
                "                resto->tamanho = sobra - 8;\n"
                "                resto->livre = 1;\n"
                "                c->tamanho = tamanho;\n"
                "            }\n"
                "            c->livre = 0;\n"
                "            return c + 1;\n"
                "        }\n"
                "        byte += c->tamanho + 8;\n"
                "    }\n"
                "    return NULL;\n"
                "}\n"
                "void meu_free(void *p)\n"
                "{\n"
                "    Cabecalho *c = (Cabecalho *)((char *)p - 8);\n"
                "    c->livre = 1;\n"
                "}\n"
                "/* " TWO("um bloco de n bytes muda para m bytes, e depois alguém pede mais 8", "a block of n bytes changes to m bytes, and then someone asks for 8 more") " */\n"
                "int main(void)\n"
                "{\n"
                "    Cabecalho *c = (Cabecalho *)heap;\n"
                "    c->tamanho = 248;\n"
                "    c->livre = 1;\n"
                "    int n = ler();\n"
                "    int m = ler();\n"
                "    char *p = meu_malloc(n);\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        p[i] = i + 1;\n"
                "    }\n"
                "    char *novo = meu_realloc(p, m);\n"
                "    int restam = n < m ? n : m;\n"
                "    if (novo == NULL) {\n"
                "        printf(\"recusado \");\n"
                "        novo = p;\n"
                "        restam = n;\n"
                "    } else {\n"
                "        printf(\"mudou \");\n"
                "    }\n"
                "    char *outro = meu_malloc(8);\n"
                "    for (int i = 0; outro != NULL && i < 8; i++) {\n"
                "        outro[i] = 99;\n"
                "    }\n"
                "    int soma = 0;\n"
                "    for (int i = 0; i < restam; i++) {\n"
                "        soma += novo[i];\n"
                "    }\n"
                "    printf(\"%d\\n\", soma);\n"
                "    return 0;\n"
                "}\n"},
};

void trial_realloc_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {16, 240}}, {2, {16, 32}}, {2, {32, 8}}, {2, {100, 140}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 100));
        case_add(in, case_pick(rng, 1, 240));
    }
}

void trial_realloc_expect(const MissionInput *in, char *out, size_t size)
{
    Heap h = {{HEAP_BYTES - HEADER}, {true}, 1};
    const int n = (int)in->v[0], m = (int)in->v[1];
    heap_take(&h, n);
    const bool moved = heap_take(&h, m) >= 0;
    const int kept = moved && m < n ? m : n;
    snprintf(out, size, "%s %d\n", moved ? "mudou" : "recusado", kept * (kept + 1) / 2);
}

/* --- um alocador inteiro --------------------------------------------------------------------------- */

const VmFile trial_architect_files[2] = {
    {"heap.h", "/* " TWO("a região começa toda em zero, e é sua para organizar", "the region starts all zero, and is yours to organize") " */\n"
               "extern int heap[64]; /* 256 bytes */\n"
               "void *meu_malloc(int bytes);\n"
               "void meu_free(void *p);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"heap.h\"\n"
                "int heap[64];\n"
                "static char *dado[3];\n"
                "static int tamanho[3];\n"
                "int inteiro(int i)\n"
                "{\n"
                "    for (int k = 0; k < tamanho[i]; k++) {\n"
                "        if (dado[i][k] != i + 1) {\n"
                "            return 0;\n"
                "        }\n"
                "    }\n"
                "    return 1;\n"
                "}\n"
                "/* " TWO("no máximo 3 blocos vivos, de até 24 bytes; no fim, um de 200", "at most 3 live blocks, of up to 24 bytes; at the end, one of 200") " */\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    for (int i = 0; i <= n; i++) {\n"
                "        int casa = i < n ? i % 3 : 0;\n"
                "        for (int k = 0; k < 3; k++) {\n"
                "            if (dado[k] != NULL && (k == casa || i == n)) {\n"
                "                if (!inteiro(k)) {\n"
                "                    printf(\"bloco estragado\\n\");\n"
                "                    return 0;\n"
                "                }\n"
                "                meu_free(dado[k]);\n"
                "                dado[k] = NULL;\n"
                "            }\n"
                "        }\n"
                "        int bytes = i < n ? ler() : 200;\n"
                "        char *p = meu_malloc(bytes);\n"
                "        if (p == NULL) {\n"
                "            printf(\"NULL com %d bytes\\n\", bytes);\n"
                "            return 0;\n"
                "        }\n"
                "        int onde = p - (char *)heap;\n"
                "        if (onde < 0 || onde + bytes > 256 || onde % 4 != 0) {\n"
                "            printf(\"lugar ruim: %d\\n\", onde);\n"
                "            return 0;\n"
                "        }\n"
                "        for (int k = 0; k < bytes; k++) {\n"
                "            p[k] = casa + 1;\n"
                "        }\n"
                "        dado[casa] = p;\n"
                "        tamanho[casa] = bytes;\n"
                "        printf(\"ok \");\n"
                "    }\n"
                "    printf(\"%s\\n\", meu_malloc(100) == NULL ? \"cheio\" : \"sobra\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_architect_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 8, 8, 8}}, {7, {6, 24, 8, 24, 8, 24, 8}}, {2, {1, 5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, i == 3 ? 23 : case_pick(rng, 4, 23), 1, 24);
    }
}

void trial_architect_expect(const MissionInput *in, char *out, size_t size)
{
    int at = 0;
    for (int i = 0; i < in->count; i++) { /* one for each, and the last */
        at += snprintf(out + at, size - (size_t)at, "ok ");
    }
    snprintf(out + at, size - (size_t)at, "cheio\n");
}
