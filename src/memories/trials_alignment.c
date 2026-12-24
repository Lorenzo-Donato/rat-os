/* What tries the exercises of Perfect Alignment. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "core/code_text.h"
#include "memories/trials.h"

static int round_up(int n, int a)
{
    return (n + a - 1) / a * a;
}

/* --- alinha ------------------------------------------------------------------------ */

const VmFile trial_align_up_files[2] = {
    {"alinha.h", "int alinha(int n, int a);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"alinha.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    int a = ler();\n"
                "    printf(\"%d\\n\", alinha(n, a));\n"
                "    return 0;\n"
                "}\n"},
};

void trial_align_up_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {13, 8}}, {2, {16, 8}}, {2, {0, 4}}, {2, {5, 1}}, {2, {1, 64}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 5000));
        case_add(in, 1 << case_pick(rng, 0, 12));
    }
}

void trial_align_up_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d\n", round_up((int)in->v[0], (int)in->v[1]));
}

/* --- a message of 5 bytes ---------------------------------------------------------- */

void trial_misaligned_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {7, 232, 3, 0, 0}}, {5, {1, 0, 0, 0, 0}}, {5, {0, 255, 255, 255, 255}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 100));
        for (int k = 0; k < 4; k++) {
            case_add(in, case_pick(rng, 0, 255));
        }
    }
}

void trial_misaligned_expect(const MissionInput *in, char *out, size_t size)
{
    uint32_t n = 0;
    for (int k = 4; k > 0; k--) {
        n = n << 8 | (uint32_t)in->v[k];
    }
    snprintf(out, size, "%d %d\n", (int)in->v[0], (int)(int32_t)n);
}

/* --- two structs ------------------------------------------------------------------- */

void trial_compare_holes_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {1, 50, 1, 50}}, {4, {1, 50, 1, 51}}, {4, {2, 50, 1, 50}}, {4, {0, 0, 0, 256}}};
    if (!FIXED(cases, i, in)) {
        for (int k = 0; k < 2; k++) {
            case_add(in, case_pick(rng, 1, 2));
            case_add(in, case_pick(rng, 900, 901));
        }
    }
}

void trial_compare_holes_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d\n", in->v[0] == in->v[2] && in->v[1] == in->v[3]);
}

/* --- pede_alinhado ------------------------------------------------------------------- */

const VmFile trial_aligned_region_files[2] = {
    {"regiao.h", "typedef struct {\n"
                 "    int base;\n"
                 "    int tamanho;\n"
                 "    int usado;\n"
                 "} Regiao;\n"
                 "int pede_alinhado(Regiao *r, int bytes, int a);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"regiao.h\"\n"
                "int main(void)\n"
                "{\n"
                "    Regiao r = {0, 0, 0};\n"
                "    r.base = ler();\n"
                "    r.tamanho = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int bytes = ler();\n"
                "        int a = ler();\n"
                "        printf(\"%d \", pede_alinhado(&r, bytes, a));\n"
                "        printf(\"(%d) \", r.usado);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* The base, the size, how many requests, and the bytes and alignment of each. */
void trial_aligned_region_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {100, 200, 1, 8, 16}}, {7, {64, 128, 2, 1, 1, 4, 64}}, {7, {10, 20, 2, 30, 1, 14, 16}}, {7, {4, 16, 2, 12, 8, 4, 4}},
    };
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 2, 10);
        case_add(in, case_pick(rng, 0, 300));
        case_add(in, case_pick(rng, 60, 600));
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, 60));
            case_add(in, 1 << case_pick(rng, 0, 6));
        }
    }
}

void trial_aligned_region_expect(const MissionInput *in, char *out, size_t size)
{
    const int base = (int)in->v[0];
    int used = 0;
    int at = 0;
    for (int i = 3; i + 1 < in->count; i += 2) {
        const int start = round_up(base + used, (int)in->v[i + 1]);
        const bool fits = start + in->v[i] <= base + in->v[1];
        used = fits ? start + (int)in->v[i] - base : used;
        at += snprintf(out + at, size - (size_t)at, "%d (%d) ", fits ? start : -1, used);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- compacta ------------------------------------------------------------------------- */

enum { REGION = 128, BLOCKS = 7 };

const VmFile trial_compact_files[2] = {
    {"blocos.h", "typedef struct {\n"
                 "    int inicio;\n"
                 "    int tamanho;\n"
                 "    int vivo;\n"
                 "} Bloco;\n"
                 "int compacta(char *memoria, Bloco *blocos, int n);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"blocos.h\"\n"
                "int main(void)\n"
                "{\n"
                "    char memoria[128];\n"
                "    Bloco blocos[7];\n"
                "    int n = ler();\n"
                "    int fim = 0;\n"
                "    for (int i = 0; i < 128; i++) {\n"
                "        memoria[i] = '.';\n"
                "    }\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        blocos[i].inicio = fim + ler();\n"
                "        blocos[i].tamanho = ler();\n"
                "        blocos[i].vivo = ler();\n"
                "        fim = blocos[i].inicio + blocos[i].tamanho;\n"
                "        for (int k = 0; k < blocos[i].tamanho; k++) {\n"
                "            memoria[blocos[i].inicio + k] = 'a' + i * 3 + k % 3;\n"
                "        }\n"
                "    }\n"
                "    int usados = compacta(memoria, blocos, n);\n"
                "    printf(\"%d \", usados);\n"
                "    for (int i = 0; i < usados && i < 128; i++) {\n"
                "        printf(\"%c\", memoria[i]);\n"
                "    }\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        printf(\" %d\", blocos[i].inicio);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* How many blocks; of each, the hole before it, its size and whether it lives. */
void trial_compact_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{7, {2, 0, 3, 0, 0, 4, 1}}, {7, {2, 0, 3, 1, 2, 3, 1}}, {4, {1, 5, 2, 0}}, {1, {0}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 2, BLOCKS);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 4));
            case_add(in, case_pick(rng, 1, 11));
            case_add(in, case_pick(rng, 0, 2) > 0);
        }
    }
}

void trial_compact_expect(const MissionInput *in, char *out, size_t size)
{
    char bytes[REGION + 1];
    int start[BLOCKS];
    const int n = (int)in->v[0];
    int used = 0;
    int end = 0;
    for (int i = 0; i < n; i++) {
        const int32_t *b = &in->v[1 + 3 * i];
        start[i] = end + (int)b[0];
        end = start[i] + (int)b[1];
        if (b[2] != 0) {
            start[i] = used;
            for (int k = 0; k < b[1]; k++) {
                bytes[used++] = (char)('a' + i * 3 + k % 3);
            }
        }
    }
    bytes[used] = 0;
    int at = snprintf(out, size, "%d %s", used, bytes);
    for (int i = 0; i < n; i++) {
        at += snprintf(out + at, size - (size_t)at, " %d", start[i]);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- a rat in 7 bytes ------------------------------------------------------------------------ */

const VmFile trial_save_files[2] = {
    {"rato.h", "typedef struct {\n"
               "    char tipo;\n"
               "    int vida;\n"
               "    short nivel;\n"
               "} Rato;\n"
               "int grava(const Rato *r, char *saida);\n"
               "void le(const char *entrada, Rato *r);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"rato.h\"\n"
                "int main(void)\n"
                "{\n"
                "    char arquivo[7];\n"
                "    Rato r;\n"
                "    r.tipo = ler();\n"
                "    r.vida = ler();\n"
                "    r.nivel = ler();\n"
                "    int n = grava(&r, arquivo);\n"
                "    printf(\"%d:\", n);\n"
                "    for (int i = 0; i < n && i < 7; i++) {\n"
                "        printf(\" %d\", arquivo[i] & 255);\n"
                "    }\n"
                "    Rato volta = {0, 0, 0};\n"
                "    le(arquivo, &volta);\n"
                "    printf(\" = %d %d %d\\n\", volta.tipo, volta.vida, volta.nivel);\n"
                "    return 0;\n"
                "}\n"},
};

void trial_save_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {1, 1000, 3}}, {3, {2, -1, -1}}, {3, {0, 200, 200}}, {3, {5, -300, -300}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 100));
        case_add(in, case_pick(rng, -1000000000, 1000000000));
        case_add(in, case_pick(rng, -30000, 30000));
    }
}

void trial_save_expect(const MissionInput *in, char *out, size_t size)
{
    const unsigned life = (unsigned)in->v[1], level = (unsigned)in->v[2];
    snprintf(out, size, "7: %d %u %u %u %u %u %u = %d %d %d\n", (int)in->v[0], life & 255, life >> 8 & 255,
             life >> 16 & 255, life >> 24, level & 255, level >> 8 & 255, (int)in->v[0], (int)in->v[1], (int)in->v[2]);
}

/* --- a bit for each block ------------------------------------------------------------------------ */

enum { MAP_BLOCKS = 32 };

const VmFile trial_fragmented_files[2] = {
    {"blocos.h", "int pede_blocos(unsigned int *mapa, int n);\n"
                 "void devolve_blocos(unsigned int *mapa, int inicio, int n);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"blocos.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int inicio[22];\n"
                "    int tamanho[22];\n"
                "    unsigned int mapa = 0;\n"
                "    int feitos = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x > 0) {\n"
                "            inicio[feitos] = pede_blocos(&mapa, x);\n"
                "            tamanho[feitos] = x;\n"
                "            printf(\"%d \", inicio[feitos]);\n"
                "            feitos++;\n"
                "        } else {\n"
                "            devolve_blocos(&mapa, inicio[-x], tamanho[-x]);\n"
                "        }\n"
                "    }\n"
                "    printf(\"=\"); // " TWO("o mapa, em quatro grupos de 8 blocos", "the map, in four groups of 8 blocks") "\n"
                "    for (int i = 0; i < 32; i += 8) {\n"
                "        printf(\" %u\", mapa >> i & 255);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* n > 0 asks for n blocks in a row; -k gives back what request k took. */
typedef struct {
    uint32_t map;
    int start[MISSION_INPUTS], size[MISSION_INPUTS];
    int made;
} Blocks;

static uint32_t run_of(int start, int n)
{
    uint32_t bits = 0;
    for (int k = start; k < start + n; k++) {
        bits |= UINT32_C(1) << k;
    }
    return bits;
}

static int blocks_ask(Blocks *b, int n)
{
    int found = -1;
    for (int s = MAP_BLOCKS - n; s >= 0; s--) {
        found = (b->map & run_of(s, n)) == 0 ? s : found;
    }
    b->map |= found < 0 ? 0 : run_of(found, n);
    b->start[b->made] = found;
    b->size[b->made++] = n;
    return found;
}

static void blocks_return(Blocks *b, int k)
{
    b->map &= ~run_of(b->start[k], b->size[k]);
    b->start[k] = -1;
}

void trial_fragmented_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 4, 4, 32}}, {4, {3, 32, 1, 0}}, {7, {6, 8, 8, 8, -1, 9, 8}},
                                  {6, {5, 31, 1, 0, 32, 31}}, {5, {4, 16, 16, -1, 16}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    Blocks b = {0};
    const int n = case_pick(rng, 6, MISSION_INPUTS - 2);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        const int back = b.made > 0 ? case_pick(rng, 0, b.made - 1) : 0;
        if (b.made > 0 && b.start[back] >= 0 && case_pick(rng, 0, 1) == 0) {
            blocks_return(&b, back);
            case_add(in, -back);
        } else {
            const int size = case_pick(rng, 1, 12);
            blocks_ask(&b, size);
            case_add(in, size);
        }
    }
}

void trial_fragmented_expect(const MissionInput *in, char *out, size_t size)
{
    Blocks b = {0};
    int at = 0;
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] > 0) {
            at += snprintf(out + at, size - (size_t)at, "%d ", blocks_ask(&b, (int)in->v[i]));
        } else {
            blocks_return(&b, (int)-in->v[i]);
        }
    }
    snprintf(out + at, size - (size_t)at, "= %u %u %u %u\n", (unsigned)(b.map & 255), (unsigned)(b.map >> 8 & 255),
             (unsigned)(b.map >> 16 & 255), (unsigned)(b.map >> 24));
}
