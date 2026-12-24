/* What tries the exercises of The Pool. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/code_text.h"
#include "memories/trials.h"

/* Asks and returns, in any order: 0 asks for one; k > 0 gives back the k-th
 * oldest still in use, counting around. Programs may hand out any free slot,
 * so what is printed does not depend on which. */
static void ask_and_return(uint32_t *rng, MissionInput *in, int most)
{
    const int n = case_pick(rng, 3, most);
    const int eager = case_pick(rng, 1, 3); /* how much it asks for each return */
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, eager) > 0 ? 0 : case_pick(rng, 1, 9));
    }
}

/* --- pool_pede e pool_devolve -------------------------------------------------------- */

enum { POOL_SLOTS = 8 };

const VmFile trial_pool_files[2] = {
    {"pool.h", "typedef struct {\n"
               "    int prox[8];\n"
               "    int livre;\n"
               "} Pool;\n"
               "\n"
               "void pool_abre(Pool *p);\n"
               "int pool_pede(Pool *p);\n"
               "void pool_devolve(Pool *p, int vaga);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"pool.h\"\n"
                "/* " TWO("0: pede uma vaga; k > 0: devolve a k-ésima mais antiga em uso", "0: asks for a slot; k > 0: gives back the k-th oldest in use") " */\n"
                "int main(void)\n"
                "{\n"
                "    Pool p;\n"
                "    int em_uso[8];\n"
                "    int usadas = 0;\n"
                "    pool_abre(&p);\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x == 0) {\n"
                "            int vaga = pool_pede(&p);\n"
                "            int repetida = 0;\n"
                "            for (int k = 0; k < usadas; k++) {\n"
                "                repetida = repetida || em_uso[k] == vaga;\n"
                "            }\n"
                "            if (vaga == -1) {\n"
                "                printf(\"cheio \");\n"
                "            } else if (vaga < 0 || vaga > 7 || repetida) {\n"
                "                printf(\"vaga %d em uso \", vaga);\n"
                "                return 0;\n"
                "            } else {\n"
                "                em_uso[usadas] = vaga;\n"
                "                usadas++;\n"
                "                printf(\"ok \");\n"
                "            }\n"
                "        } else if (usadas > 0) {\n"
                "            int k = (x - 1) % usadas;\n"
                "            pool_devolve(&p, em_uso[k]);\n"
                "            usadas--;\n"
                "            for (int j = k; j < usadas; j++) {\n"
                "                em_uso[j] = em_uso[j + 1];\n"
                "            }\n"
                "        }\n"
                "    }\n"
                "    printf(\"= %d\\n\", usadas);\n"
                "    return 0;\n"
                "}\n"},
};

void trial_pool_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 0, 0, 0}}, {6, {5, 0, 0, 1, 0, 0}}, {5, {4, 0, 1, 0, 0}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    if (i == 3) { /* one more than there are */
        case_add(in, 12);
        for (int k = 0; k < 9; k++) {
            case_add(in, 0);
        }
        case_add(in, 4);
        case_add(in, 0);
        case_add(in, 0);
        return;
    }
    ask_and_return(rng, in, 22);
}

void trial_pool_expect(const MissionInput *in, char *out, size_t size)
{
    int used = 0, at = 0;
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] > 0) {
            used -= used > 0;
        } else if (used == POOL_SLOTS) {
            at += snprintf(out + at, size - (size_t)at, "cheio ");
        } else {
            at += snprintf(out + at, size - (size_t)at, "ok ");
            used++;
        }
    }
    snprintf(out + at, size - (size_t)at, "= %d\n", used);
}

/* --- a mesma vaga duas vezes ----------------------------------------------------------- */

void trial_twice_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {12, 7, 9}}, {3, {4, 7, 9}}, {3, {10, 1, 2}}, {3, {9, 5, 6}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 20));
        case_add(in, case_pick(rng, 1, 50));
        case_add(in, case_pick(rng, 51, 99));
    }
}

void trial_twice_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d %d\n", (int)in->v[1], (int)in->v[2]);
}

/* --- slab --------------------------------------------------------------------------------- */

enum { SLAB_SLOTS = 24, SLAB_PAGE = 8 };

const VmFile trial_slab_files[2] = {
    {"slab.h", "/* " TWO("3 páginas de 8 vagas; o bit v de usadas[p] vale 1 se a vaga v da página p está em uso", "3 pages of 8 slots; bit v of usadas[p] is 1 if slot v of page p is in use") " */\n"
               "typedef struct {\n"
               "    unsigned usadas[3];\n"
               "} Slab;\n"
               "\n"
               "int slab_pede(Slab *s);\n"
               "void slab_devolve(Slab *s, int vaga);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"slab.h\"\n"
                "/* " TWO("0: pede uma vaga; k > 0: devolve a k-ésima vaga em uso", "0: asks for a slot; k > 0: gives back the k-th slot in use") " */\n"
                "int main(void)\n"
                "{\n"
                "    Slab s = {{0, 0, 0}};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        if (x == 0) {\n"
                "            printf(\"%d \", slab_pede(&s));\n"
                "        } else {\n"
                "            for (int v = 0; v < 24 && x > 0; v++) {\n"
                "                if (s.usadas[v / 8] >> v % 8 & 1) {\n"
                "                    x--;\n"
                "                    if (x == 0) {\n"
                "                        slab_devolve(&s, v);\n"
                "                    }\n"
                "                }\n"
                "            }\n"
                "        }\n"
                "    }\n"
                "    int vazias = 0;\n"
                "    for (int p = 0; p < 3; p++) {\n"
                "        vazias += s.usadas[p] == 0;\n"
                "    }\n"
                "    printf(\"= %d\\n\", vazias);\n"
                "    return 0;\n"
                "}\n"},
};

void trial_slab_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{6, {5, 0, 0, 0, 2, 0}}, {4, {3, 0, 1, 0}}, {3, {2, 0, 0}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    if (i == 3 || i == 4) { /* into a second page, and back to the first */
        case_add(in, 14);
        for (int k = 0; k < 14; k++) {
            case_add(in, k == 10 ? 3 : k == 11 && i == 4 ? 8 : 0);
        }
        return;
    }
    ask_and_return(rng, in, 23);
}

void trial_slab_expect(const MissionInput *in, char *out, size_t size)
{
    bool used[SLAB_SLOTS] = {false};
    int at = 0, empty = 0;
    for (int i = 1; i < in->count; i++) {
        int left = (int)in->v[i];
        int slot = 0;
        if (left == 0) {
            while (slot < SLAB_SLOTS && used[slot]) {
                slot++;
            }
            if (slot < SLAB_SLOTS) {
                used[slot] = true;
            }
            at += snprintf(out + at, size - (size_t)at, "%d ", slot < SLAB_SLOTS ? slot : -1);
            continue;
        }
        for (; slot < SLAB_SLOTS && left > 0; slot++) {
            if (used[slot] && --left == 0) {
                used[slot] = false;
            }
        }
    }
    for (int p = 0; p < SLAB_SLOTS; p += SLAB_PAGE) {
        bool any = false;
        for (int v = p; v < p + SLAB_PAGE; v++) {
            any = any || used[v];
        }
        empty += !any;
    }
    snprintf(out + at, size - (size_t)at, "= %d\n", empty);
}

/* --- the size of a slot ------------------------------------------------------------------------- */

const VmFile trial_slot_size_files[2] = {
    {"vagas.h", "int custo(const int *pedidos, int n, int vaga);\n"
                "int melhor_vaga(const int *pedidos, int n, const int *opcoes, int m);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"vagas.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int pedidos[16];\n"
                "    int opcoes[5];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        pedidos[i] = ler();\n"
                "    }\n"
                "    int m = ler();\n"
                "    for (int i = 0; i < m; i++) {\n"
                "        opcoes[i] = ler();\n"
                "    }\n"
                "    for (int i = 0; i < m; i++) {\n"
                "        printf(\"%d \", custo(pedidos, n, opcoes[i]));\n"
                "    }\n"
                "    printf(\"= %d\\n\", melhor_vaga(pedidos, n, opcoes, m));\n"
                "    return 0;\n"
                "}\n"},
};

static int slot_cost(const MissionInput *in, int slot)
{
    int cost = 0;
    for (int i = 1; i <= in->v[0]; i++) {
        cost += ((int)in->v[i] + slot - 1) / slot * (slot + 4);
    }
    return cost;
}

/* How many requests, and them; how many sizes, and them. */
void trial_slot_size_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {2, 10, 20, 1, 16}}, {6, {2, 32, 32, 2, 16, 32}}, {5, {1, 8, 2, 32, 8}},
                                  {5, {1, 24, 2, 12, 28}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 15), m = case_pick(rng, 2, 5);
        const int most = 1 << case_pick(rng, 4, 8);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, most));
        }
        case_add(in, m);
        for (int k = 0; k < m; k++) {
            case_add(in, 8 * case_pick(rng, 1, 16));
        }
    }
}

void trial_slot_size_expect(const MissionInput *in, char *out, size_t size)
{
    const int first = (int)in->v[0] + 2;
    int best = (int)in->v[first], at = 0;
    for (int i = first; i < in->count; i++) {
        const int slot = (int)in->v[i];
        at += snprintf(out + at, size - (size_t)at, "%d ", slot_cost(in, slot));
        best = slot_cost(in, slot) < slot_cost(in, best) ? slot : best;
    }
    snprintf(out + at, size - (size_t)at, "= %d\n", best);
}

/* --- everything in the address -------------------------------------------------------------------- */

const VmFile trial_keith_files[2] = {
    {"keith.h", "int potencia(int bytes);\n"
                "int pagina(int endereco);\n"
                "int vaga(int endereco, int tamanho);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include \"keith.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int bytes = ler();\n"
                "    int endereco = ler();\n"
                "    int tamanho = potencia(bytes);\n"
                "    printf(\"%d %d\", tamanho, pagina(endereco));\n"
                "    if (tamanho >= 16) {\n"
                "        printf(\" %d\", vaga(endereco, tamanho));\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* A request, and an address in one of the pages of its size. */
void trial_keith_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {100, 8192}}, {2, {128, 8447}}, {2, {1, 4095}}, {2, {4096, 12288}}, {2, {17, 4129}},
                                  {2, {65, 20607}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 1 << case_pick(rng, 3, 12)));
        case_add(in, case_pick(rng, 0, 1000000));
    }
}

void trial_keith_expect(const MissionInput *in, char *out, size_t size)
{
    const int address = (int)in->v[1];
    int bytes = 16;
    while (bytes < in->v[0]) {
        bytes *= 2;
    }
    snprintf(out, size, "%d %d %d\n", bytes, address - address % 4096, address % 4096 / bytes);
}
