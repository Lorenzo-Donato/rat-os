/* Act 9: Data-Oriented Design, with hundreds of rats drawn from a seed. */
#include <stdio.h>

#include "core/campaign_parts.h"

/* --- colunas ----------------------------------------------------------------- */

static const VmFile colunas_files[] = {
    {"ratos.h", "#define MAX 240\n"
                "// Um vetor de structs: a ficha inteira de cada rato.\n"
                "struct Rato { int id; int fome; int energia; int x; };\n"
                "// Uma struct de vetores: uma coluna para cada campo.\n"
                "struct Ratos {\n"
                "    int id[MAX];\n"
                "    int fome[MAX];\n"
                "    int energia[MAX];\n"
                "    int x[MAX];\n"
                "    int n;\n"
                "};\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"ratos.h\"\n"
                "void separa(struct Rato *t, int n, struct Ratos *r);\n"
                "int famintos(struct Ratos *r);\n"
                "static struct Rato fichas[MAX];\n"
                "static struct Ratos colunas;\n"
                "static int semente;\n"
                "static int sorteia(int limite) {\n"
                "    semente = (semente * 75 + 74) % 65537;\n"
                "    return semente % limite;\n"
                "}\n"
                "int main(void) {\n"
                "    semente = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        fichas[i].id = 100 + i;\n"
                "        fichas[i].fome = sorteia(10);\n"
                "        fichas[i].energia = sorteia(10);\n"
                "        fichas[i].x = sorteia(100);\n"
                "    }\n"
                "    separa(fichas, n, &colunas);\n"
                "    int soma = 0;\n"
                "    for (int i = 0; i < n; i++) { soma += colunas.x[i]; }\n"
                "    printf(\"Famintos: %d\\n\", famintos(&colunas));\n"
                "    printf(\"Soma de x: %d\\nUltimo: %d\\n\", soma, colunas.id[n - 1]);\n"
                "    return 0;\n"
                "}\n"},
};

static void colunas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {1, 8}}, {2, {7, 1}}, {2, {3, 60}}, {2, {11, 240}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 60000));
        case_add(in, case_pick(rng, 100, 240));
    }
}

static void colunas_expect(const MissionInput *in, char *out, size_t size)
{
    int seed = (int)in->v[0], hungry = 0, sum = 0;
    const int n = (int)in->v[1];
    for (int i = 0; i < n; i++) {
        const int hunger = case_drawn(&seed, 10);
        const int energy = case_drawn(&seed, 10);
        sum += case_drawn(&seed, 100);
        hungry += hunger > 5 && energy < 4;
    }
    snprintf(out, size, "Famintos: %d\nSoma de x: %d\nUltimo: %d\n", hungry, sum, 99 + n);
}

/* --- sistemas ---------------------------------------------------------------- */

static const VmFile sistemas_files[] = {
    {"mundo.h", "#define MAX 200\n"
                "struct Mundo {\n"
                "    int x[MAX];\n"
                "    int vx[MAX];\n"
                "    int energia[MAX];\n"
                "    int n;\n"
                "};\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"mundo.h\"\n"
                "void passo(struct Mundo *m);\n"
                "static struct Mundo m;\n"
                "static int semente;\n"
                "static int sorteia(int limite) {\n"
                "    semente = (semente * 75 + 74) % 65537;\n"
                "    return semente % limite;\n"
                "}\n"
                "int main(void) {\n"
                "    semente = ler();\n"
                "    m.n = ler();\n"
                "    int turnos = ler();\n"
                "    for (int i = 0; i < m.n; i++) {\n"
                "        m.x[i] = sorteia(100);\n"
                "        m.vx[i] = sorteia(41) / 4 * 4 - 20;\n"
                "        m.energia[i] = 50;\n"
                "    }\n"
                "    for (int t = 0; t < turnos; t++) { passo(&m); }\n"
                "    int soma = 0, energia = 0, fora = 0;\n"
                "    for (int i = 0; i < m.n; i++) {\n"
                "        soma += m.x[i];\n"
                "        energia += m.energia[i];\n"
                "        fora += m.x[i] < 0 || m.x[i] > 99;\n"
                "    }\n"
                "    printf(\"Fora: %d\\nSoma de x: %d\\nEnergia: %d\\n\", fora, soma, energia);\n"
                "    return 0;\n"
                "}\n"},
};

static void sistemas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {1, 6, 1}}, {3, {2, 40, 2}}, {3, {9, 200, 4}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 60000));
        case_add(in, case_pick(rng, 80, 200));
        case_add(in, case_pick(rng, 1, 4));
    }
}

static void sistemas_expect(const MissionInput *in, char *out, size_t size)
{
    int seed = (int)in->v[0], sum = 0, energy = 0;
    for (int i = 0; i < in->v[1]; i++) {
        int x = case_drawn(&seed, 100);
        int v = case_drawn(&seed, 41) / 4 * 4 - 20;
        for (int t = 0; t < in->v[2]; t++) {
            x += v;
            if (x < 0 || x > 99) {
                x = x < 0 ? 0 : 99;
                v = -v;
            }
        }
        sum += x;
        energy += 50 - (v != 0 ? (int)in->v[2] : 0);
    }
    snprintf(out, size, "Fora: 0\nSoma de x: %d\nEnergia: %d\n", sum, energy);
}

/* --- lotes ------------------------------------------------------------------- */

static const VmFile lotes_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void em_lotes(int *v, int n, int lote, void (*f)(int *v, int n));\n"
                "static int fome[300];\n"
                "static int chamadas;\n"
                "static int semente;\n"
                "static int sorteia(int limite) {\n"
                "    semente = (semente * 75 + 74) % 65537;\n"
                "    return semente % limite;\n"
                "}\n"
                "// Um passo do sistema: a fome de todos sobe 1.\n"
                "static void aumenta(int *v, int n) {\n"
                "    chamadas++;\n"
                "    for (int i = 0; i < n; i++) { v[i]++; }\n"
                "}\n"
                "int main(void) {\n"
                "    semente = ler();\n"
                "    int n = ler();\n"
                "    int lote = ler();\n"
                "    for (int i = 0; i < n; i++) { fome[i] = sorteia(10); }\n"
                "    em_lotes(fome, n, lote, aumenta);\n"
                "    int soma = 0;\n"
                "    for (int i = 0; i < n; i++) { soma += fome[i]; }\n"
                "    printf(\"Chamadas: %d\\nSoma: %d\\n\", chamadas, soma);\n"
                "    return 0;\n"
                "}\n"},
};

static void lotes_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {3, {1, 10, 4}},
        {3, {2, 12, 4}},     /* nobody left over: no empty batch either */
        {3, {3, 3, 8}},      /* a single batch, and not a full one */
        {3, {4, 300, 64}},
    };
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 60000));
        case_add(in, case_pick(rng, 50, 300));
        case_add(in, case_pick(rng, 2, 64));
    }
}

static void lotes_expect(const MissionInput *in, char *out, size_t size)
{
    int seed = (int)in->v[0], sum = 0;
    const int n = (int)in->v[1], batch = (int)in->v[2];
    for (int i = 0; i < n; i++) {
        sum += case_drawn(&seed, 10) + 1;
    }
    snprintf(out, size, "Chamadas: %d\nSoma: %d\n", (n + batch - 1) / batch, sum);
}

/* --- the list ---------------------------------------------------------------- */

const Mission data_missions[DATA_MISSIONS] = {
    {
        .id = "colunas", .act = 9, .concept = CONCEPT_DATA,
        .title = {"De fichas a colunas", "From records to columns"},
        .brief = {"A colônia tem até 240 ratos num vetor de structs. Escreva void separa(struct Rato *t, int n, struct "
                  "Ratos *r), que põe cada campo no seu vetor, e int famintos(struct Ratos *r): quantos têm fome > 5 e "
                  "energia < 4.",
                  "The colony has up to 240 rats in an array of structs. Write void separa(struct Rato *t, int n, struct "
                  "Ratos *r), which puts each field in its own array, and int famintos(struct Ratos *r): how many have "
                  "fome > 5 and energia < 4."},
        .hint = {"O rato i vira r->id[i], r->fome[i], r->energia[i] e r->x[i]: o mesmo índice em todas as colunas. Falta "
                 "copiar uma delas.",
                 "Rat i becomes r->id[i], r->fome[i], r->energia[i] and r->x[i]: the same index in every column. One of "
                 "them is not copied yet."},
        .starter = "#include \"ratos.h\"\n"
                   "\n"
                   "void separa(struct Rato *t, int n,\n"
                   "            struct Ratos *r) {\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        r->id[i] = t[i].id;\n"
                   "        r->fome[i] = t[i].fome;\n"
                   "        r->x[i] = t[i].x;\n"
                   "        // Alguma coluna ficou vazia?\n"
                   "    }\n"
                   "    r->n = n;\n"
                   "}\n"
                   "\n"
                   "int famintos(struct Ratos *r) {\n"
                   "    int total = 0;\n"
                   "    for (int i = 0; i < r->n; i++) {\n"
                   "        // Só duas colunas passam por aqui.\n"
                   "        if (r->fome[i] > 5 && r->energia[i] < 4) {\n"
                   "            total++;\n"
                   "        }\n"
                   "    }\n"
                   "    return total;\n"
                   "}\n",
        .starter_en = "#include \"ratos.h\"\n"
                      "\n"
                      "void separa(struct Rato *t, int n,\n"
                      "            struct Ratos *r) {\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        r->id[i] = t[i].id;\n"
                      "        r->fome[i] = t[i].fome;\n"
                      "        r->x[i] = t[i].x;\n"
                      "        // Was any column left empty?\n"
                      "    }\n"
                      "    r->n = n;\n"
                      "}\n"
                      "\n"
                      "int famintos(struct Ratos *r) {\n"
                      "    int total = 0;\n"
                      "    for (int i = 0; i < r->n; i++) {\n"
                      "        // Only two columns go through here.\n"
                      "        if (r->fome[i] > 5 && r->energia[i] < 4) {\n"
                      "            total++;\n"
                      "        }\n"
                      "    }\n"
                      "    return total;\n"
                      "}\n",
        .function = "separa", FILES(colunas_files),
        .make = colunas_make, .expect = colunas_expect, .par = 5200,
    },
    {
        .id = "sistemas", .act = 9, .concept = CONCEPT_DATA,
        .title = {"A colônia em sistemas", "The colony in systems"},
        .brief = {"Cada turno passa por três sistemas, um depois do outro, e cada um percorre só as suas colunas: move "
                  "soma vx a x; bate segura x entre 0 e 99 e inverte vx; cansa tira 1 de energia de quem tem vx "
                  "diferente de 0. Falta cansa.",
                  "Each turn goes through three systems, one after the other, and each walks only its own columns: move "
                  "adds vx to x; bate keeps x between 0 and 99 and flips vx; cansa takes 1 energy from whoever has vx "
                  "other than 0. cansa is missing."},
        .hint = {"void cansa(int *energia, const int *vx, int n): um laço com um if (vx[i] != 0). Depois chame-a em "
                 "passo, por último.",
                 "void cansa(int *energia, const int *vx, int n): a loop with an if (vx[i] != 0). Then call it in passo, "
                 "last of all."},
        .starter = "#include \"mundo.h\"\n"
                   "\n"
                   "static void move(int *x, const int *vx, int n) {\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        x[i] += vx[i];\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "static void bate(int *x, int *vx, int n) {\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        if (x[i] < 0 || x[i] > 99) {\n"
                   "            x[i] = x[i] < 0 ? 0 : 99;\n"
                   "            vx[i] = -vx[i];\n"
                   "        }\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "// Falta o sistema cansa.\n"
                   "\n"
                   "void passo(struct Mundo *m) {\n"
                   "    move(m->x, m->vx, m->n);\n"
                   "    bate(m->x, m->vx, m->n);\n"
                   "}\n",
        .starter_en = "#include \"mundo.h\"\n"
                      "\n"
                      "static void move(int *x, const int *vx, int n) {\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        x[i] += vx[i];\n"
                      "    }\n"
                      "}\n"
                      "\n"
                      "static void bate(int *x, int *vx, int n) {\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        if (x[i] < 0 || x[i] > 99) {\n"
                      "            x[i] = x[i] < 0 ? 0 : 99;\n"
                      "            vx[i] = -vx[i];\n"
                      "        }\n"
                      "    }\n"
                      "}\n"
                      "\n"
                      "// The system cansa is missing.\n"
                      "\n"
                      "void passo(struct Mundo *m) {\n"
                      "    move(m->x, m->vx, m->n);\n"
                      "    bate(m->x, m->vx, m->n);\n"
                      "}\n",
        .function = "passo", FILES(sistemas_files),
        .make = sistemas_make, .expect = sistemas_expect, .par = 6500,
    },
    {
        .id = "lotes", .act = 9, .concept = CONCEPT_DATA,
        .title = {"Centenas, em lotes", "Hundreds, in batches"},
        .brief = {"Chamar uma função para cada rato custa uma chamada por rato. Escreva void em_lotes(int *v, int n, int "
                  "lote, void (*f)(int *v, int n)): chama f para cada trecho de lote valores; o último trecho pode ser "
                  "menor.",
                  "Calling a function for each rat costs one call per rat. Write void em_lotes(int *v, int n, int lote, "
                  "void (*f)(int *v, int n)): it calls f for each stretch of lote values; the last stretch may be "
                  "smaller."},
        .hint = {"O trecho começa em v + i e tem lote valores, ou só n - i, se faltar menos que isso. O laço anda de "
                 "lote em lote enquanto i < n.",
                 "The stretch starts at v + i and has lote values, or just n - i if fewer are left. The loop goes lote "
                 "by lote while i < n."},
        .starter = "void em_lotes(int *v, int n, int lote,\n"
                   "              void (*f)(int *v, int n)) {\n"
                   "    // E os que sobram no fim?\n"
                   "    for (int i = 0; i + lote <= n; i += lote) {\n"
                   "        f(v + i, lote);\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void em_lotes(int *v, int n, int lote,\n"
                      "              void (*f)(int *v, int n)) {\n"
                      "    // What about those left at the end?\n"
                      "    for (int i = 0; i + lote <= n; i += lote) {\n"
                      "        f(v + i, lote);\n"
                      "    }\n"
                      "}\n",
        .function = "em_lotes", FILES(lotes_files),
        .make = lotes_make, .expect = lotes_expect, .need = NEED_CALLBACK, .par = 2450,
    },
};
