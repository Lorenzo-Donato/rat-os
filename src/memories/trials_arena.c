/* What tries the exercises of The Arena. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/code_text.h"
#include "memories/trials.h"

/* --- arena_alloc ---------------------------------------------------------------- */

const VmFile trial_alloc_files[2] = {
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
void trial_alloc_make(int i, uint32_t *rng, MissionInput *in)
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

void trial_alloc_expect(const MissionInput *in, char *out, size_t size)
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

const VmFile trial_mark_files[2] = {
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
                "/* " TWO("> 0: pede esses bytes; 0: marca; -1: volta à marca; -2: marca inválida", "> 0: asks for those bytes; 0: marks; -1: back to the mark; -2: invalid mark") " */\n"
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

void trial_mark_make(int i, uint32_t *rng, MissionInput *in)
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

void trial_mark_expect(const MissionInput *in, char *out, size_t size)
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

void trial_nodes_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 1, 2, 3}}, {2, {1, 9}}, {6, {5, 1, 2, 3, 4, 5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, i == 3 ? 20 : case_pick(rng, 1, 20), -30, 60);
    }
}

void trial_nodes_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t back[MISSION_INPUTS];
    int n = (int)in->v[0];
    for (int i = 0; i < n; i++) {
        back[i] = in->v[n - i];
    }
    case_print(back, n, out, size);
}

/* --- o vetor devolvido ----------------------------------------------------------- */

void trial_escaped_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 5, 7}}, {2, {1, 3}}, {4, {3, 0, -1, 4}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 12), -30, 60);
    }
}

void trial_escaped_expect(const MissionInput *in, char *out, size_t size)
{
    int at = 0;
    for (int times = 2; times <= 4; times += 2) {
        for (int i = 1; i < in->count; i++) {
            at += snprintf(out + at, size - (size_t)at, "%d ", (int)in->v[i] * times);
        }
        at += snprintf(out + at, size - (size_t)at, "\n");
    }
}

/* --- arena que cresce -------------------------------------------------------------- */

enum { CHAIN_ROOM = 16 };

const VmFile trial_chain_files[2] = {
    {"arena.h", "typedef struct Bloco {\n"
                "    struct Bloco *prox;\n"
                "    int usado;\n"
                "    int dados[16];\n"
                "} Bloco;\n"
                "\n"
                "typedef struct {\n"
                "    Bloco *atual;\n"
                "} Arena;\n"
                "\n"
                "int *arena_pede(Arena *a, int n);\n"
                "void arena_solta(Arena *a);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"arena.h\"\n"
                "int main(void)\n"
                "{\n"
                "    Arena a = {NULL};\n"
                "    int soma = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int casas = ler();\n"
                "        int *p = arena_pede(&a, casas);\n"
                "        if (p == NULL) {\n"
                "            printf(\"NULL\\n\");\n"
                "            return 0;\n"
                "        }\n"
                "        for (int k = 0; k < casas; k++) {\n"
                "            p[k] = i + 1;\n"
                "        }\n"
                "    }\n"
                "    int blocos = 0;\n"
                "    for (Bloco *b = a.atual; b != NULL; b = b->prox) {\n"
                "        blocos++;\n"
                "        for (int k = 0; k < b->usado; k++) {\n"
                "            soma += b->dados[k];\n"
                "        }\n"
                "    }\n"
                "    printf(\"%d %d\\n\", blocos, soma);\n"
                "    arena_solta(&a);\n"
                "    printf(\"%d\\n\", a.atual == NULL);\n"
                "    return 0;\n"
                "}\n"},
};

void trial_chain_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 10, 4, 8}}, {2, {1, 16}}, {3, {2, 16, 1}}, {1, {0}}, {5, {4, 9, 9, 9, 7}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), 1, CHAIN_ROOM);
    }
}

void trial_chain_expect(const MissionInput *in, char *out, size_t size)
{
    int blocks = 0, used = CHAIN_ROOM, sum = 0;
    for (int i = 1; i < in->count; i++) {
        const int n = (int)in->v[i];
        if (used + n > CHAIN_ROOM) {
            blocks++;
            used = 0;
        }
        used += n;
        sum += i * n;
    }
    snprintf(out, size, "%d %d\n1\n", blocks, sum);
}
