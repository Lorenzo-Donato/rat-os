/* What tries the exercises of Beyond malloc and of Allocation Wars. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "core/code_text.h"
#include "memories/trials.h"

/* --- classes de tamanho ---------------------------------------------------------------- */

const VmFile trial_class_files[2] = {
    {"classes.h", "int classe(int bytes);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"classes.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        printf(\"%d \", classe(ler()));\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_class_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 1, 16, 17, 100}}, {4, {3, 128, 129, 160}}, {6, {5, 161, 256, 257, 320, 321}},
                                  {4, {3, 1000, 2049, 4096}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 12);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, 16 << case_pick(rng, 0, 8)));
        }
    }
}

void trial_class_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t classes[MISSION_INPUTS];
    for (int i = 1; i < in->count; i++) {
        const int32_t bytes = in->v[i];
        int32_t step = 16;
        while (bytes > step * 8) {
            step *= 2;
        }
        classes[i - 1] = (bytes + step - 1) / step * step;
    }
    case_print(classes, in->count - 1, out, size);
}

/* --- devolvido por outra thread ----------------------------------------------------------- */

enum { PAGE_SLOTS = 4 };

/* 0 asks; 1 is a return by the owner; 2, by another thread. */
void trial_remote_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{7, {6, 0, 0, 0, 0, 2, 0}}, {7, {6, 0, 0, 0, 0, 1, 0}}, {6, {5, 0, 0, 0, 0, 0}}, {4, {3, 0, 2, 0}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 4, 22);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 4) < 3 ? 0 : case_pick(rng, 1, 2));
        }
    }
}

void trial_remote_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t got[MISSION_INPUTS];
    int used = 0, asked = 0;
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] == 0) {
            got[asked++] = used < PAGE_SLOTS;
            used += used < PAGE_SLOTS;
        } else {
            used -= used > 0;
        }
    }
    case_print(got, asked, out, size);
}

/* --- dois índices ---------------------------------------------------------------------------- */

const VmFile trial_tlsf_files[2] = {
    {"tlsf.h", "void tlsf_indice(int bytes, int *fl, int *sl);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"tlsf.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int fl = -1;\n"
                "        int sl = -1;\n"
                "        tlsf_indice(ler(), &fl, &sl);\n"
                "        printf(\"%d,%d \", fl, sl);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_tlsf_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 64, 100, 460}}, {5, {4, 16, 19, 20, 31}}, {4, {3, 127, 128, 4095}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 10);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            const int base = 16 << case_pick(rng, 0, 8);
            case_add(in, base + case_pick(rng, 0, base - 1));
        }
    }
}

void trial_tlsf_expect(const MissionInput *in, char *out, size_t size)
{
    int at = 0;
    for (int i = 1; i < in->count; i++) {
        int first = 0;
        while (in->v[i] >> (first + 1) > 0) {
            first++;
        }
        const int second = (int)(in->v[i] >> (first - 2)) & 3;
        at += snprintf(out + at, size - (size_t)at, "%d,%d ", first, second);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- a primeira lista com blocos ---------------------------------------------------------------- */

const VmFile trial_bitmap_files[2] = {
    {"mapa.h", "int proxima(unsigned mapa, int desde);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"mapa.h\"\n"
                "/* " TWO("de três em três: duas listas com blocos, e a partir de qual procurar", "in threes: two lists with blocks, and which one to search from") " */\n"
                "int main(void)\n"
                "{\n"
                "    unsigned mapa = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        mapa = 1u << ler();\n"
                "        mapa = mapa | 1u << ler();\n"
                "        printf(\"%d \", proxima(mapa, ler()));\n"
                "    }\n"
                "    printf(\"%d\\n\", proxima(0, 0));\n"
                "    return 0;\n"
                "}\n"},
};

void trial_bitmap_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {1, 5, 9, 2}}, {7, {2, 5, 9, 6, 31, 5, 31}}, {7, {2, 0, 4, 0, 16, 3, 20}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 4, 7);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            const int at = case_pick(rng, 16, 31);
            case_add(in, at);
            case_add(in, case_pick(rng, 14, 31));
            case_add(in, case_pick(rng, 0, 9) == 0 ? case_pick(rng, 0, 31) : case_pick(rng, 0, at - 10));
        }
    }
}

void trial_bitmap_expect(const MissionInput *in, char *out, size_t size)
{
    int at = 0;
    for (int i = 1; i + 2 < in->count; i += 3) {
        int next = -1;
        for (int k = i; k < i + 2; k++) {
            if (in->v[k] >= in->v[i + 2] && (next < 0 || in->v[k] < next)) {
                next = (int)in->v[k];
            }
        }
        at += snprintf(out + at, size - (size_t)at, "%d ", next);
    }
    snprintf(out + at, size - (size_t)at, "-1\n");
}

/* --- criar e destruir ratos ----------------------------------------------------------------------- */

const VmFile trial_scan_files[2] = {
    {"ratos.h", "#define MAX_RATOS 64\n"
                "int cria_rato(void);          /* " TWO("uma vaga de 0 a 63, ou -1", "a slot from 0 to 63, or -1") " */\n"
                "void destroi_rato(int vaga);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"ratos.h\"\n"
                "static int fila[64];\n"
                "static int vivo[64];\n"
                "/* " TWO("cria os primeiros e depois troca o mais antigo por um novo, várias vezes", "creates the first ones, then swaps the oldest for a new one, many times") " */\n"
                "int main(void)\n"
                "{\n"
                "    int vivos = ler();\n"
                "    int trocas = ler();\n"
                "    int certos = 0;\n"
                "    for (int i = 0; i < vivos + trocas; i++) {\n"
                "        int casa = i % vivos;\n"
                "        if (i >= vivos) {\n"
                "            vivo[fila[casa]] = 0;\n"
                "            destroi_rato(fila[casa]);\n"
                "        }\n"
                "        int vaga = cria_rato();\n"
                "        if (vaga < 0 || vaga >= MAX_RATOS || vivo[vaga]) {\n"
                "            printf(\"vaga %d ruim\\n\", vaga);\n"
                "            return 0;\n"
                "        }\n"
                "        vivo[vaga] = 1;\n"
                "        fila[casa] = vaga;\n"
                "        certos++;\n"
                "    }\n"
                "    printf(\"%d\", certos);\n"
                "    for (int i = vivos; i < MAX_RATOS; i++) {\n"
                "        cria_rato();\n"
                "    }\n"
                "    printf(\" %d\\n\", cria_rato());\n"
                "    return 0;\n"
                "}\n"},
};

void trial_scan_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {2, 3}}, {2, {64, 1}}, {2, {1, 40}}, {2, {60, 200}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 30, 64));
        case_add(in, case_pick(rng, 20, 200));
    }
}

void trial_scan_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d -1\n", (int)(in->v[0] + in->v[1]));
}

/* --- o caso comum e o pior --------------------------------------------------------------------------- */

void trial_worst_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{8, {7, 3, 2, 3, 90, 2, 3, 3}}, {2, {1, 5}}, {5, {4, 9, 1, 8, 2}}, {4, {3, 7, 7, 7}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 22);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 6) == 0 ? case_pick(rng, 40, 400) : case_pick(rng, 1, 12));
        }
    }
}

void trial_worst_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t sorted[MISSION_INPUTS];
    const int n = (int)in->v[0];
    for (int i = 0; i < n; i++) {
        int at = i;
        for (; at > 0 && sorted[at - 1] > in->v[1 + i]; at--) {
            sorted[at] = sorted[at - 1];
        }
        sorted[at] = in->v[1 + i];
    }
    snprintf(out, size, "%d %d\n", (int)sorted[(n - 1) / 2], (int)sorted[n - 1]);
}

/* --- a small cache ------------------------------------------------------------------------------------- */

const VmFile trial_cache_files[2] = {
    {"cache.h", "int faltas(const int *enderecos, int n, int casas);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"cache.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int enderecos[64];\n"
                "    int casas = ler();\n"
                "    int ratos = ler();\n"
                "    int bytes = ler();\n"
                "    int separados = ler();\n"
                "    // " TWO("lê dois campos de cada rato: numa struct, e em dois vetores", "reads two fields of each rat: in a struct, and in two arrays") "\n"
                "    for (int i = 0; i < ratos; i++) {\n"
                "        enderecos[2 * i] = i * bytes;\n"
                "        enderecos[2 * i + 1] = i * bytes + bytes / 2;\n"
                "    }\n"
                "    printf(\"%d \", faltas(enderecos, 2 * ratos, casas));\n"
                "    for (int i = 0; i < ratos; i++) {\n"
                "        enderecos[2 * i] = i * 4;\n"
                "        enderecos[2 * i + 1] = separados + i * 4;\n"
                "    }\n"
                "    printf(\"%d\\n\", faltas(enderecos, 2 * ratos, casas));\n"
                "    return 0;\n"
                "}\n"},
};

enum { CACHE_LINE = 64, CACHE_PLACES = 8 };

/* The lines in the cache, by their place; true if this one had to come. */
static bool cache_misses(int *place, int places, int address)
{
    const int line = address / CACHE_LINE;
    const bool miss = place[line % places] != line;
    place[line % places] = line;
    return miss;
}

/* The places, the rats, the bytes of each, and where the second array starts. */
void trial_cache_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {4, 16, 32, 64}}, {4, {4, 16, 32, 256}}, {4, {1, 8, 128, 1024}}, {4, {8, 32, 64, 128}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, CACHE_PLACES));
        case_add(in, case_pick(rng, 1, 32));
        case_add(in, 8 * case_pick(rng, 1, 32));
        case_add(in, 128 + 32 * case_pick(rng, 0, 30));
    }
}

void trial_cache_expect(const MissionInput *in, char *out, size_t size)
{
    int misses[2] = {0, 0};
    for (int way = 0; way < 2; way++) {
        int place[CACHE_PLACES];
        memset(place, -1, sizeof place);
        for (int i = 0; i < in->v[1]; i++) {
            const int first = i * (way == 0 ? (int)in->v[2] : 4);
            const int second = first + (int)(way == 0 ? in->v[2] / 2 : in->v[3]);
            misses[way] += cache_misses(place, (int)in->v[0], first);
            misses[way] += cache_misses(place, (int)in->v[0], second);
        }
    }
    snprintf(out, size, "%d %d\n", misses[0], misses[1]);
}

/* --- arrays of one field --------------------------------------------------------------------------------- */

const VmFile trial_soa_files[2] = {
    {"ratos.h", "typedef struct {\n"
                "    int x;\n"
                "    int vida;\n"
                "    char nome[24];\n"
                "} Rato;\n"
                "typedef struct {\n"
                "    int n;\n"
                "    int x[16];\n"
                "    int vida[16];\n"
                "} Ratos;\n"
                "void separa(const Rato *v, int n, Ratos *r);\n"
                "void anda(Ratos *r, int dx);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"ratos.h\"\n"
                "int main(void)\n"
                "{\n"
                "    static Rato v[16];\n"
                "    static Ratos r;\n"
                "    int dx = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        v[i].x = ler();\n"
                "        v[i].vida = ler();\n"
                "    }\n"
                "    separa(v, n, &r);\n"
                "    anda(&r, dx);\n"
                "    printf(\"%d:\", r.n);\n"
                "    for (int i = 0; i < r.n && i < 16; i++) {\n"
                "        printf(\" %d/%d\", r.x[i], r.vida[i]);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* The step, how many rats, and the x and health of each. */
void trial_soa_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {5, 2, 10, 3, 20, 0}}, {2, {1, 0}}, {4, {-3, 1, 0, 1}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 11);
        case_add(in, case_pick(rng, -9, 9));
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 100));
            case_add(in, case_pick(rng, -2, 5));
        }
    }
}

void trial_soa_expect(const MissionInput *in, char *out, size_t size)
{
    int at = snprintf(out, size, "%d:", (int)in->v[1]);
    for (int i = 2; i + 1 < in->count; i += 2) {
        const int32_t step = in->v[i + 1] > 0 ? in->v[0] : 0;
        at += snprintf(out + at, size - (size_t)at, " %d/%d", (int)(in->v[i] + step), (int)in->v[i + 1]);
    }
    snprintf(out + at, size - (size_t)at, "\n");
}

/* --- only the living ---------------------------------------------------------------------------------------- */

const VmFile trial_dense_files[2] = {
    {"vivos.h", "typedef struct {\n"
                "    int n;\n"
                "    int numero[24];\n"
                "    int vida[24];\n"
                "} Vivos;\n"
                "int enterra(Vivos *r);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"vivos.h\"\n"
                "int main(void)\n"
                "{\n"
                "    static Vivos r;\n"
                "    int total = ler();\n"
                "    r.n = total;\n"
                "    for (int i = 0; i < total; i++) {\n"
                "        r.numero[i] = i;\n"
                "        r.vida[i] = ler();\n"
                "    }\n"
                "    int fora = enterra(&r);\n"
                "    printf(\"%d %d:\", fora, r.n);\n"
                "    for (int k = 0; k < total; k++) { // " TWO("em qualquer ordem", "in any order") "\n"
                "        for (int i = 0; i < r.n && i < 24; i++) {\n"
                "            if (r.numero[i] == k) {\n"
                "                printf(\" %d/%d\", k, r.vida[i]);\n"
                "            }\n"
                "        }\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

void trial_dense_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 3, 0, 2, 0}}, {4, {3, 0, 0, 0}}, {1, {0}}, {4, {3, 1, 2, 3}}, {3, {2, 5, -1}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 22), -3, 4);
    }
}

void trial_dense_expect(const MissionInput *in, char *out, size_t size)
{
    int living = 0;
    for (int i = 1; i < in->count; i++) {
        living += in->v[i] > 0;
    }
    int at = snprintf(out, size, "%d %d:", (int)in->v[0] - living, living);
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] > 0) {
            at += snprintf(out + at, size - (size_t)at, " %d/%d", i - 1, (int)in->v[i]);
        }
    }
    snprintf(out + at, size - (size_t)at, "\n");
}
