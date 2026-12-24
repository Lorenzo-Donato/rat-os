/* What tries the exercises of First Bytes, Beneath the Stack and Point of
 * No Return. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "memories/trials.h"

/* --- chapter 01 ------------------------------------------------------------------ */

void trial_narrow_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 100, 100}}, {3, {2, 3, 4}}, {4, {3, 50, 50, 28}}, {2, {1, 900}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), 0, 400);
    }
}

void trial_narrow_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d\n", sum);
}

const VmFile trial_byte_of_files[2] = {
    {"bytes.h", "int byte_de(const void *p, int k);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"bytes.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    for (int k = 0; k < 4; k++) {\n"
                "        printf(\"%d \", byte_de(&n, k));\n"
                "    }\n"
                "    char texto[4] = \"abc\";\n"
                "    printf(\"%d\\n\", byte_de(texto, 1));\n"
                "    return 0;\n"
                "}\n"},
};

void trial_byte_of_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {1000}}, {1, {0}}, {1, {-1}}, {1, {305419896}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -1000000000, 1000000000));
    }
}

void trial_byte_of_expect(const MissionInput *in, char *out, size_t size)
{
    const uint32_t n = (uint32_t)in->v[0];
    snprintf(out, size, "%u %u %u %u %d\n", (unsigned)(n & 255), (unsigned)(n >> 8 & 255), (unsigned)(n >> 16 & 255),
             (unsigned)(n >> 24), 'b');
}

const VmFile trial_copy_bytes_files[2] = {
    {"copia.h", "void copia(void *destino, const void *origem, int n);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"copia.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    int de[20] = {0};\n"
                "    int para[22];\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        de[i] = ler();\n"
                "    }\n"
                "    for (int i = 0; i < 22; i++) {\n"
                "        para[i] = -7;\n"
                "    }\n"
                "    copia(para + 1, de, n * sizeof(int));\n"
                "    for (int i = 0; i < n + 2; i++) {\n"
                "        printf(\"%d \", para[i]);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_copy_bytes_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 5, 0, 1000}}, {2, {1, -1}}, {1, {0}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -100000, 100000);
    }
}

void trial_copy_bytes_expect(const MissionInput *in, char *out, size_t size)
{
    int at = snprintf(out, size, "-7 ");
    for (int i = 1; i < in->count; i++) {
        at += snprintf(out + at, size - (size_t)at, "%d ", (int)in->v[i]);
    }
    snprintf(out + at, size - (size_t)at, "-7 \n");
}

/* --- chapter 02 ------------------------------------------------------------------ */

void trial_dead_frame_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {2}}, {1, {0}}, {1, {-3}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -500, 500));
    }
}

void trial_dead_frame_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[5];
    for (int i = 0; i < 5; i++) {
        v[i] = in->v[0] * (i + 1) * (i + 1);
    }
    case_print(v, 5, out, size);
}

enum { KEPT = 8 };

const VmFile trial_history_files[2] = {
    {"historico.h", "void registra(int valor);\n"
                    "int lembra(int k);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"historico.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x >= 0) {\n"
                "            registra(x);\n"
                "        } else {\n"
                "            printf(\"%d \", lembra(-x - 1));\n"
                "        }\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* A value to keep, or -1 - k to ask for the one of k records ago. */
void trial_history_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {1, -1}}, {5, {4, 30, 40, -1, -2}}, {4, {3, 0, -1, -2}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = case_pick(rng, 14, MISSION_INPUTS - 1);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        const bool asks = k > 2 && case_pick(rng, 0, 2) == 0;
        case_add(in, asks ? -case_pick(rng, 1, KEPT + 2) : case_pick(rng, 0, 99));
    }
}

void trial_history_expect(const MissionInput *in, char *out, size_t size)
{
    int kept[MISSION_INPUTS];
    int n = 0;
    int at = 0;
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] >= 0) {
            kept[n++] = (int)in->v[i];
            continue;
        }
        const int k = (int)-in->v[i] - 1;
        at += snprintf(out + at, size - (size_t)at, "%d ", k < n && k < KEPT ? kept[n - 1 - k] : -1);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

void trial_scratch_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 123, 40}}, {4, {3, 0, 9, 10}}, {3, {2, 2147483647, 1000000000}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 12), 0, 999999);
    }
}

void trial_scratch_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t sums[MISSION_INPUTS];
    for (int i = 1; i < in->count; i++) {
        sums[i - 1] = 0;
        for (int32_t x = in->v[i]; x > 0; x /= 10) {
            sums[i - 1] += x % 10;
        }
    }
    case_print(sums, in->count - 1, out, size);
}

/* --- chapter 03 ------------------------------------------------------------------ */

void trial_param_size_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {1, 2, 3, 4, 5, 6}}, {6, {0, 0, 0, 0, 0, 9}}, {6, {-1, 1, -1, 1, -1, 1}}};
    if (!FIXED(cases, i, in)) {
        for (int k = 0; k < 6; k++) {
            case_add(in, case_pick(rng, -50, 50));
        }
    }
}

void trial_param_size_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 0; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d\n", sum);
}

void trial_nowhere_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 4, 9, 2}}, {4, {3, -5, -2, -9}}, {4, {3, 8, 8, 1}}, {2, {1, 0}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -60, 60);
    }
}

void trial_nowhere_expect(const MissionInput *in, char *out, size_t size)
{
    int best = 1;
    for (int i = 2; i < in->count; i++) {
        if (in->v[i] > in->v[best]) {
            best = i;
        }
    }
    snprintf(out, size, "%d %d\n", (int)in->v[best], best - 1);
}

/* The cell after the last is never written: whoever reads it is caught. */
const VmFile trial_range_files[2] = {
    {"trecho.h", "const int *procura(const int *inicio, const int *fim, int alvo);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"trecho.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int alvo = ler();\n"
                "    int n = ler();\n"
                "    int *v = malloc((n + 1) * sizeof(int));\n"
                "    if (v == NULL) {\n"
                "        return 1;\n"
                "    }\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        v[i] = ler();\n"
                "    }\n"
                "    const int *fim = v + n;\n"
                "    const int *p = procura(v, fim, alvo);\n"
                "    while (p != fim) {\n"
                "        printf(\"%d \", (int)(p - v));\n"
                "        p = procura(p + 1, fim, alvo);\n"
                "    }\n"
                "    printf(\". %d\\n\", (int)(p - v));\n"
                "    free(v);\n"
                "    return 0;\n"
                "}\n"},
};

void trial_range_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {7, 3, 5, 7, 7}}, {4, {1, 2, 5, 6}}, {2, {4, 0}}, {3, {9, 1, 9}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 5));
        case_list(in, rng, case_pick(rng, 0, 20), 0, 5);
    }
}

void trial_range_expect(const MissionInput *in, char *out, size_t size)
{
    int at = 0;
    for (int i = 2; i < in->count; i++) {
        if (in->v[i] == in->v[0]) {
            at += snprintf(out + at, size - (size_t)at, "%d ", i - 2);
        }
    }
    snprintf(out + at, size - (size_t)at, ". %d\n", in->count - 2);
}

enum { CORRIDOR = 16 };

const VmFile trial_overlap_files[2] = {
    {"move.h", "void move(void *destino, const void *origem, int n);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"move.h\"\n"
                "int main(void)\n"
                "{\n"
                "    char b[17];\n"
                "    for (int i = 0; i < 16; i++) {\n"
                "        b[i] = 'a' + i;\n"
                "    }\n"
                "    b[16] = 0;\n"
                "    int destino = ler();\n"
                "    int origem = ler();\n"
                "    int n = ler();\n"
                "    move(b + destino, b + origem, n);\n"
                "    printf(\"%s\\n\", b);\n"
                "    return 0;\n"
                "}\n"},
};

/* Where to, where from, and how many bytes. */
void trial_overlap_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 0, 4}}, {3, {0, 2, 4}}, {3, {8, 0, 8}}, {3, {5, 5, 3}}, {3, {1, 0, 15}}, {3, {0, 9, 0}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 12);
        case_add(in, case_pick(rng, 0, CORRIDOR - n));
        case_add(in, case_pick(rng, 0, CORRIDOR - n));
        case_add(in, n);
    }
}

void trial_overlap_expect(const MissionInput *in, char *out, size_t size)
{
    char b[CORRIDOR + 1] = "abcdefghijklmnop";
    memmove(b + in->v[0], b + in->v[1], (size_t)in->v[2]);
    snprintf(out, size, "%s\n", b);
}

const VmFile trial_two_stars_files[2] = {
    {"lista.h", "typedef struct No {\n"
                "    int valor;\n"
                "    struct No *prox;\n"
                "} No;\n"
                "void tira(No **lista, int valor);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"lista.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int valor = ler();\n"
                "    int n = ler();\n"
                "    No *lista = NULL;\n"
                "    No *ultimo = NULL;\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        No *no = malloc(sizeof(No));\n"
                "        if (no == NULL) {\n"
                "            return 1;\n"
                "        }\n"
                "        no->valor = ler();\n"
                "        no->prox = NULL;\n"
                "        if (ultimo == NULL) {\n"
                "            lista = no;\n"
                "        } else {\n"
                "            ultimo->prox = no;\n"
                "        }\n"
                "        ultimo = no;\n"
                "    }\n"
                "    tira(&lista, valor);\n"
                "    while (lista != NULL) {\n"
                "        No *prox = lista->prox;\n"
                "        printf(\"%d \", lista->valor);\n"
                "        free(lista);\n"
                "        lista = prox;\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_two_stars_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{7, {2, 5, 2, 5, 2, 2, 7}}, {4, {3, 2, 1, 4}}, {2, {1, 0}}, {5, {6, 3, 6, 6, 6}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 4));
        case_list(in, rng, case_pick(rng, 0, 16), 0, 4);
    }
}

void trial_two_stars_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t kept[MISSION_INPUTS];
    int n = 0;
    for (int i = 2; i < in->count; i++) {
        if (in->v[i] != in->v[0]) {
            kept[n++] = in->v[i];
        }
    }
    case_print(kept, n, out, size);
}
