/* What tries the exercises of Memory Kingdom. */
#include <string.h>
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/code_text.h"
#include "memories/trials.h"

/* --- pilha com cabeçalho ------------------------------------------------------------- */

enum { STACK_CELLS = 64 };

const VmFile trial_stack_files[2] = {
    {"pilha.h", "typedef struct {\n"
                "    int dados[64];\n"
                "    int topo;   /* " TWO("a primeira casa livre", "the first free cell") " */\n"
                "    int ultimo; /* " TWO("onde está o cabeçalho do último pedaço, ou -1", "where the header of the last piece is, or -1") " */\n"
                "} Pilha;\n"
                "\n"
                "int *pilha_pede(Pilha *p, int n);\n"
                "void pilha_devolve(Pilha *p);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"pilha.h\"\n"
                "/* " TWO("n > 0: pede n casas e escreve em todas; 0: devolve o último pedaço", "n > 0: asks for n cells and writes in all; 0: gives back the last piece") " */\n"
                "int main(void)\n"
                "{\n"
                "    Pilha p;\n"
                "    p.topo = 0;\n"
                "    p.ultimo = -1;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int casas = ler();\n"
                "        if (casas == 0) {\n"
                "            pilha_devolve(&p);\n"
                "        } else {\n"
                "            int *v = pilha_pede(&p, casas);\n"
                "            if (v == NULL) {\n"
                "                printf(\"NULL \");\n"
                "            } else {\n"
                "                for (int k = 0; k < casas; k++) {\n"
                "                    v[k] = 1000 + i;\n"
                "                }\n"
                "            }\n"
                "        }\n"
                "        printf(\"%d \", p.topo);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_stack_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {5, 4, 2, 0, 0, 3}}, {3, {2, 0, 5}}, {5, {4, 40, 30, 22, 1}}, {4, {3, 63, 0, 64}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 2, 22);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 2) == 0 ? 0 : case_pick(rng, 1, 14));
        }
    }
}

void trial_stack_expect(const MissionInput *in, char *out, size_t size)
{
    int starts[MISSION_INPUTS];
    int count = 0, top = 0, at = 0;
    for (int i = 1; i < in->count; i++) {
        const int cells = (int)in->v[i];
        if (cells == 0) {
            top = count > 0 ? starts[--count] : top;
        } else if (top + 1 + cells > STACK_CELLS) {
            at += snprintf(out + at, size - (size_t)at, "NULL ");
        } else {
            starts[count++] = top;
            top += 1 + cells;
        }
        at += snprintf(out + at, size - (size_t)at, "%d ", top);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- primeiro e melhor ---------------------------------------------------------------- */

const VmFile trial_fits_files[2] = {
    {"livres.h", "int primeiro(int *livres, int n, int bytes);\n"
                 "int melhor(int *livres, int n, int bytes);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"livres.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int livres[20];\n"
                "    int bytes = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        livres[i] = ler();\n"
                "    }\n"
                "    printf(\"%d %d\\n\", primeiro(livres, n, bytes), melhor(livres, n, bytes));\n"
                "    return 0;\n"
                "}\n"},
};

void trial_fits_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {24, 4, 16, 64, 24, 32}}, {5, {40, 3, 8, 16, 32}}, {5, {8, 3, 32, 16, 16}},
                                  {2, {8, 0}}, {4, {16, 2, 16, 16}}, {5, {20, 3, 24, 64, 20}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 20);
        case_add(in, case_pick(rng, 1, 14) * 8);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, 16) * 8);
        }
    }
}

void trial_fits_expect(const MissionInput *in, char *out, size_t size)
{
    int first = -1, best = -1;
    for (int i = 0; i < in->v[1]; i++) {
        const int32_t gap = in->v[2 + i];
        if (gap < in->v[0]) {
            continue;
        }
        first = first < 0 ? i : first;
        best = best < 0 || gap < in->v[2 + best] ? i : best;
    }
    snprintf(out, size, "%d %d\n", first, best);
}

/* --- vizinhos livres ------------------------------------------------------------------- */

enum { MOST_BLOCKS = 6 };

/* The sizes of n blocks, how many are given back, and which, in order. */
void trial_coalesce_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {2, 16, 24, 2, 0, 1}}, {6, {2, 16, 24, 2, 1, 0}}, {8, {3, 8, 8, 8, 3, 0, 2, 1}},
                                  {7, {3, 8, 40, 16, 2, 0, 2}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = case_pick(rng, 2, MOST_BLOCKS);
    int order[MOST_BLOCKS];
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 1, 8) * 8);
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

void trial_coalesce_expect(const MissionInput *in, char *out, size_t size)
{
    bool open[MOST_BLOCKS] = {false};
    const int n = (int)in->v[0];
    int at = 0;
    for (int i = n + 2; i < in->count; i++) {
        int largest = 0, run = 0;
        open[in->v[i]] = true;
        for (int k = 0; k < n; k++) {
            run = open[k] ? run + (int)in->v[1 + k] : 0;
            largest = run > largest ? run : largest;
        }
        at += snprintf(out + at, size - (size_t)at, "%d ", largest);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- parceiros -------------------------------------------------------------------------- */

enum { UNIT = 16, UNITS = 16, REGION = UNIT * UNITS };

const VmFile trial_buddy_files[2] = {
    {"buddy.h", "/* " TWO("a região tem 256 bytes, e o menor bloco, 16", "the region has 256 bytes, and the smallest block, 16") " */\n"
                "/* " TWO("livres[i]: tamanho do bloco livre que começa no byte i * 16, ou 0", "livres[i]: size of the free block that starts at byte i * 16, or 0") " */\n"
                "void buddy_devolve(int *livres, int inicio, int tamanho);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"buddy.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int livres[16];\n"
                "    for (int i = 0; i < 16; i++) {\n"
                "        livres[i] = 0;\n"
                "    }\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int inicio = ler();\n"
                "        int tamanho = ler();\n"
                "        buddy_devolve(livres, inicio, tamanho);\n"
                "    }\n"
                "    for (int i = 0; i < 16; i++) {\n"
                "        if (livres[i] != 0) {\n"
                "            printf(\"%d:%d \", i * 16, livres[i]);\n"
                "        }\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* Splits the region as an allocator would, and gives back some of the blocks. */
void trial_buddy_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {2, 0, 64, 64, 64}}, {5, {2, 64, 64, 128, 64}}, {3, {1, 0, 256}},
                                  {7, {3, 32, 32, 0, 16, 16, 16}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    struct { int start, size; } block[11] = {{0, REGION}}, kept;
    int n = 1;
    for (int tries = case_pick(rng, 3, 30); tries > 0 && n < 11; tries--) {
        const int k = case_pick(rng, 0, n - 1);
        if (block[k].size > UNIT) {
            block[k].size /= 2;
            block[n].start = block[k].start + block[k].size;
            block[n++].size = block[k].size;
        }
    }
    for (int k = n - 1; k > 0; k--) {
        const int other = case_pick(rng, 0, k);
        kept = block[k];
        block[k] = block[other];
        block[other] = kept;
    }
    const int back = case_pick(rng, 0, 1) == 0 ? n : case_pick(rng, 1, n);
    case_add(in, back);
    for (int k = 0; k < back; k++) {
        case_add(in, block[k].start);
        case_add(in, block[k].size);
    }
}

void trial_buddy_expect(const MissionInput *in, char *out, size_t size)
{
    int open[UNITS] = {0};
    int at = 0;
    for (int i = 1; i + 1 < in->count; i += 2) {
        open[in->v[i] / UNIT] = (int)in->v[i + 1];
    }
    /* the order they came back in does not change the end */
    for (int bytes = UNIT; bytes < REGION; bytes *= 2) {
        for (int k = 0; k < UNITS; k += 2 * bytes / UNIT) {
            if (open[k] == bytes && open[k + bytes / UNIT] == bytes) {
                open[k] = 2 * bytes;
                open[k + bytes / UNIT] = 0;
            }
        }
    }
    for (int k = 0; k < UNITS; k++) {
        if (open[k] != 0) {
            at += snprintf(out + at, size - (size_t)at, "%d:%d ", k * UNIT, open[k]);
        }
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- buddy_pede -------------------------------------------------------------------------------------- */

const VmFile trial_buddy_split_files[2] = {
    {"buddy.h", "/* " TWO("a região tem 256 bytes, e o menor bloco, 16", "the region has 256 bytes, and the smallest block, 16") " */\n"
                "/* " TWO("livres[i]: tamanho do bloco livre que começa no byte i * 16, ou 0", "livres[i]: size of the free block that starts at byte i * 16, or 0") " */\n"
                "int buddy_pede(int *livres, int bytes);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"buddy.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int livres[16];\n"
                "    for (int i = 0; i < 16; i++) {\n"
                "        livres[i] = 0;\n"
                "    }\n"
                "    livres[0] = 256;\n"
                "    int inicio[20];\n"
                "    int tamanho[20];\n"
                "    int feitos = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x < 0) { // " TWO("devolve um bloco, sem juntar", "gives a block back, without joining") "\n"
                "            livres[inicio[-x - 1] / 16] = tamanho[-x - 1];\n"
                "            continue;\n"
                "        }\n"
                "        inicio[feitos] = buddy_pede(livres, x);\n"
                "        printf(\"%d \", inicio[feitos]);\n"
                "        tamanho[feitos] = 16;\n"
                "        while (tamanho[feitos] < x) {\n"
                "            tamanho[feitos] *= 2;\n"
                "        }\n"
                "        feitos++;\n"
                "    }\n"
                "    printf(\"=\");\n"
                "    for (int i = 0; i < 16; i++) {\n"
                "        if (livres[i] != 0) {\n"
                "            printf(\" %d:%d\", i * 16, livres[i]);\n"
                "        }\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* n > 0 asks for n bytes; -k gives back what the k-th request took, and
 * nothing is joined. */
typedef struct {
    int open[UNITS];
    int start[MISSION_INPUTS], size[MISSION_INPUTS];
    int made;
} Split;

/* The front half goes on, so the back halves are all there is to record. */
static int split_ask(Split *s, int bytes)
{
    int need = UNIT, best = -1;
    while (need < bytes) {
        need *= 2;
    }
    for (int k = UNITS - 1; k >= 0; k--) {
        best = s->open[k] >= need && (best < 0 || s->open[k] <= s->open[best]) ? k : best;
    }
    if (best >= 0) {
        for (int half = s->open[best] / 2; half >= need; half /= 2) {
            s->open[best + half / UNIT] = half;
        }
        s->open[best] = 0;
    }
    s->start[s->made] = best;
    s->size[s->made++] = need;
    return best < 0 ? -1 : best * UNIT;
}

static void split_return(Split *s, int k)
{
    s->open[s->start[k]] = s->size[k];
    s->start[k] = -1;
}

void trial_buddy_split_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {1, 60}}, {4, {3, 16, 128, 16}}, {3, {2, 256, 1}}, {5, {4, 100, 10, 60, 32}},
                                  {6, {5, 128, 16, -1, 16, 16}}, {2, {1, 257}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    Split s = {.open = {REGION}};
    const int n = case_pick(rng, 4, 18), most = 1 << case_pick(rng, 4, 8);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        const int back = s.made > 0 ? case_pick(rng, 0, s.made - 1) : 0;
        if (s.made > 0 && s.start[back] >= 0 && case_pick(rng, 0, 1) == 0) {
            split_return(&s, back);
            case_add(in, -back - 1);
        } else {
            const int bytes = case_pick(rng, 1, most);
            split_ask(&s, bytes);
            case_add(in, bytes);
        }
    }
}

void trial_buddy_split_expect(const MissionInput *in, char *out, size_t size)
{
    Split s = {.open = {REGION}};
    int at = 0;
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] < 0) {
            split_return(&s, (int)-in->v[i] - 1);
        } else {
            at += snprintf(out + at, size - (size_t)at, "%d ", split_ask(&s, (int)in->v[i]));
        }
    }
    at += snprintf(out + at, size - (size_t)at, "=");
    for (int k = 0; k < UNITS; k++) {
        if (s.open[k] != 0) {
            at += snprintf(out + at, size - (size_t)at, " %d:%d", k * UNIT, s.open[k]);
        }
    }
    snprintf(out + at, size - (size_t)at, "\n");
}
