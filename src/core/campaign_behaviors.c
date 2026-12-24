/* Behavior as a value: a table of functions for each kind of rat, a
 * function that returns another, and a sort that asks what comes first. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* --- oficio ------------------------------------------------------------------ */

static void oficio_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {4, 3, 0, 5, 1, 2, 2, 3}},
        {4, {3, 1, 2, 5}},  /* half of an odd number */
        {4, {8, 1, 1, 0}},
        {6, {1, 2, 2, 1, 0, 1}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 3, 10);
    case_add(in, case_pick(rng, 1, 12));
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 2));
        case_add(in, case_pick(rng, 1, 9));
    }
}

static void oficio_expect(const MissionInput *in, char *out, size_t size)
{
    static const int meal[] = {3, 1, 2};
    const int hours = (int)in->v[0];
    int yield = 0, food = 0;
    for (int k = 2; k + 1 < in->count; k += 2) {
        const int kind = (int)in->v[k], strength = (int)in->v[k + 1];
        yield += kind == 0 ? strength * hours : kind == 1 ? strength + hours : strength * hours / 2;
        food += meal[kind];
    }
    snprintf(out, size, "Producao: %d\nComida: %d\n", yield, food);
}

/* --- cerebro ----------------------------------------------------------------- */

static const VmFile cerebro_files[] = {
    {"planos.h", "struct Rato;\n"
                 "typedef void (*Plano)(struct Rato *r);\n"
                 "struct Rato {\n"
                 "    int x;\n"
                 "    int energia;\n"
                 "    Plano plano;\n"
                 "};\n"
                 "void foge(struct Rato *r);\n"
                 "void come(struct Rato *r);\n"
                 "void procura(struct Rato *r);\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"planos.h\"\n"
                "Plano escolhe(struct Rato *r, int perigo);\n"
                "void foge(struct Rato *r) { r->x -= 2; r->energia--; }\n"
                "void come(struct Rato *r) { r->energia += 3; }\n"
                "void procura(struct Rato *r) { r->x++; r->energia--; }\n"
                "int main(void) {\n"
                "    struct Rato r = {0, 5, procura};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        r.plano = escolhe(&r, ler());\n"
                "        r.plano(&r);\n"
                "        printf(\"%d \", r.x);\n"
                "    }\n"
                "    printf(\"\\nEnergia: %d\\n\", r.energia);\n"
                "    return 0;\n"
                "}\n"},
};

static void cerebro_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {3, 0, 0, 0}},
        {4, {3, 0, 0, 1}},           /* hungry, and in danger */
        {3, {2, 1, 1}},
        {7, {6, 0, 0, 0, 0, 1, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 5, 16);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 2) == 0);
    }
}

static void cerebro_expect(const MissionInput *in, char *out, size_t size)
{
    int x = 0, energy = 5;
    size_t used = 0;
    for (int i = 1; i < in->count; i++) {
        const bool flees = in->v[i] != 0;
        const bool eats = !flees && energy < 4;
        x += flees ? -2 : !eats;
        energy += eats ? 3 : -1;
        used += (size_t)snprintf(out + used, size - used, "%d ", x);
    }
    snprintf(out + used, size - used, "\nEnergia: %d\n", energy);
}

/* --- comparador -------------------------------------------------------------- */

static const VmFile comparador_files[] = {
    {"rato.h", "struct Rato {\n"
               "    int id;\n"
               "    int fome;\n"
               "};\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"rato.h\"\n"
                "void ordena(void *v, int n, int bytes,\n"
                "            int (*cmp)(const void *, const void *));\n"
                "int por_id(const void *a, const void *b) {\n"
                "    const struct Rato *x = a;\n"
                "    const struct Rato *y = b;\n"
                "    return x->id - y->id;\n"
                "}\n"
                "int por_fome(const void *a, const void *b) {\n"
                "    const struct Rato *x = a;\n"
                "    const struct Rato *y = b;\n"
                "    // O mais faminto primeiro; no empate, o menor id.\n"
                "    return x->fome != y->fome ? y->fome - x->fome : por_id(a, b);\n"
                "}\n"
                "int main(void) {\n"
                "    struct Rato t[10];\n"
                "    int fome = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        t[i].id = ler();\n"
                "        t[i].fome = ler();\n"
                "    }\n"
                "    ordena(t, n, sizeof t[0], fome ? por_fome : por_id);\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d:%d \", t[i].id, t[i].fome); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void comparador_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {0, 3, 7, 1, 2, 9, 5, 4}},
        {8, {1, 3, 7, 1, 2, 9, 5, 4}},
        {6, {1, 2, 8, 3, 6, 3}},       /* a tie */
        {4, {0, 1, 5, 5}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 3, 9);
    case_add(in, case_pick(rng, 0, 1));
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, 10 * case_pick(rng, 1, 9) + k); /* never the same twice */
        case_add(in, case_pick(rng, 0, 9));
    }
}

/* Counts, for each rat, how many come before it. */
static void comparador_expect(const MissionInput *in, char *out, size_t size)
{
    const int32_t *rat = in->v + 2;
    const int n = (int)in->v[1];
    int at[MISSION_INPUTS] = {0};
    for (int i = 0; i < n; i++) {
        int before = 0;
        for (int j = 0; j < n; j++) {
            const bool hungrier = in->v[0] != 0 && rat[2 * j + 1] != rat[2 * i + 1];
            before += hungrier ? rat[2 * j + 1] > rat[2 * i + 1] : rat[2 * j] < rat[2 * i];
        }
        at[before] = i;
    }
    size_t used = 0;
    for (int i = 0; i < n; i++) {
        used += (size_t)snprintf(out + used, size - used, "%d:%d ", (int)rat[2 * at[i]], (int)rat[2 * at[i] + 1]);
    }
    snprintf(out + used, size - used, "\n");
}

/* --- the list ---------------------------------------------------------------- */

const Mission behavior_missions[BEHAVIOR_MISSIONS] = {
    {
        .id = "oficio", .act = 8, .concept = CONCEPT_CALLBACKS,
        .title = {"Cada rato, um ofício", "Each rat, a trade"},
        .brief = {"Leia horas, n e, para cada rato, tipo e força. Minerador (0) rende força * horas e come 3; batedor "
                  "(1) rende força + horas e come 1. Falta o construtor (2): rende força * horas / 2 e come 2. Some tudo "
                  "sem perguntar o tipo no laço.",
                  "Read the hours, n and, for each rat, type and strength. A miner (0) yields strength * hours and eats "
                  "3; a scout (1) yields strength + hours and eats 1. The builder (2) is missing: strength * hours / 2, "
                  "eats 2. Add it all without asking the type in the loop."},
        .hint = {"Escreva constroi e almoca, junte as duas em const Oficio construtor = {constroi, almoca}; e ponha "
                 "&construtor na casa 2 de oficios.",
                 "Write build and have_lunch, join them in const Trade builder = {build, have_lunch}; and put &builder "
                 "in cell 2 of trades."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "typedef struct Rato Rato;\n"
                   "typedef struct {\n"
                   "    int (*rende)(const Rato *r, int horas);\n"
                   "    int (*come)(const Rato *r);\n"
                   "} Oficio;\n"
                   "struct Rato {\n"
                   "    const Oficio *oficio;\n"
                   "    int forca;\n"
                   "};\n"
                   "\n"
                   "int cava(const Rato *r, int horas) {\n"
                   "    return r->forca * horas;\n"
                   "}\n"
                   "int muito(const Rato *r) { return 3; }\n"
                   "int explora(const Rato *r, int horas) {\n"
                   "    return r->forca + horas;\n"
                   "}\n"
                   "int pouco(const Rato *r) { return 1; }\n"
                   "\n"
                   "const Oficio minerador = {cava, muito};\n"
                   "const Oficio batedor = {explora, pouco};\n"
                   "// Falta o construtor.\n"
                   "\n"
                   "int main(void) {\n"
                   "    const Oficio *oficios[] = {\n"
                   "        &minerador, &batedor, &minerador};\n"
                   "    int horas = ler();\n"
                   "    int n = ler();\n"
                   "    int producao = 0;\n"
                   "    int comida = 0;\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        Rato r;\n"
                   "        r.oficio = oficios[ler()];\n"
                   "        r.forca = ler();\n"
                   "        producao += r.oficio->rende(&r, horas);\n"
                   "        comida += r.oficio->come(&r);\n"
                   "    }\n"
                   "\n"
                   "    printf(\"Producao: %d\\n\", producao);\n"
                   "    printf(\"Comida: %d\\n\", comida);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "typedef struct Rat Rat;\n"
                      "typedef struct {\n"
                      "    int (*yield)(const Rat *r, int hours);\n"
                      "    int (*eat)(const Rat *r);\n"
                      "} Trade;\n"
                      "struct Rat {\n"
                      "    const Trade *trade;\n"
                      "    int strength;\n"
                      "};\n"
                      "\n"
                      "int dig(const Rat *r, int hours) {\n"
                      "    return r->strength * hours;\n"
                      "}\n"
                      "int a_lot(const Rat *r) { return 3; }\n"
                      "int explore(const Rat *r, int hours) {\n"
                      "    return r->strength + hours;\n"
                      "}\n"
                      "int a_little(const Rat *r) { return 1; }\n"
                      "\n"
                      "const Trade miner = {dig, a_lot};\n"
                      "const Trade scout = {explore, a_little};\n"
                      "// The builder is missing.\n"
                      "\n"
                      "int main(void) {\n"
                      "    const Trade *trades[] = {\n"
                      "        &miner, &scout, &miner};\n"
                      "    int hours = ler();\n"
                      "    int n = ler();\n"
                      "    int output = 0;\n"
                      "    int food = 0;\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        Rat r;\n"
                      "        r.trade = trades[ler()];\n"
                      "        r.strength = ler();\n"
                      "        output += r.trade->yield(&r, hours);\n"
                      "        food += r.trade->eat(&r);\n"
                      "    }\n"
                      "\n"
                      "    printf(\"Producao: %d\\n\", output);\n"
                      "    printf(\"Comida: %d\\n\", food);\n"
                      "    return 0;\n"
                      "}\n",
        .make = oficio_make, .expect = oficio_expect, .need = NEED_CALLBACK, .par = 105,
    },
    {
        .id = "cerebro", .act = 8, .concept = CONCEPT_CALLBACKS,
        .title = {"O rato troca de plano", "The rat changes plans"},
        .brief = {"Plano é um ponteiro para função. Escreva Plano escolhe(struct Rato *r, int perigo), que devolve a "
                  "função do próximo turno: com perigo, foge; senão, com energia menor que 4, come; senão, procura.",
                  "Plano (plan) is a pointer to a function. Write Plano escolhe(struct Rato *r, int perigo), which "
                  "returns the function for the next turn: with danger, foge (flee); else, with energy below 4, come "
                  "(eat); else, procura (search)."},
        .hint = {"Devolva o nome, sem parênteses: return foge; dá a função, return foge(r); a chamaria agora. E pergunte "
                 "primeiro o mais urgente.",
                 "Return the name, without parentheses: return foge; gives the function, return foge(r); would call it "
                 "now. And ask the most urgent thing first."},
        .starter = "#include \"planos.h\"\n"
                   "\n"
                   "Plano escolhe(struct Rato *r, int perigo) {\n"
                   "    // Comer com um gato na porta?\n"
                   "    if (r->energia < 4) {\n"
                   "        return come;\n"
                   "    }\n"
                   "    if (perigo) {\n"
                   "        return foge;\n"
                   "    }\n"
                   "    return procura;\n"
                   "}\n",
        .starter_en = "#include \"planos.h\"\n"
                      "\n"
                      "Plano escolhe(struct Rato *r, int perigo) {\n"
                      "    // Eating with a cat at the door?\n"
                      "    if (r->energia < 4) {\n"
                      "        return come;\n"
                      "    }\n"
                      "    if (perigo) {\n"
                      "        return foge;\n"
                      "    }\n"
                      "    return procura;\n"
                      "}\n",
        .function = "escolhe", FILES(cerebro_files),
        .make = cerebro_make, .expect = cerebro_expect, .par = 155,
    },
    {
        .id = "comparador", .act = 9, .concept = CONCEPT_CALLBACKS,
        .title = {"Ordenar qualquer coisa", "Sorting anything"},
        .brief = {"Escreva void ordena(void *v, int n, int bytes, int (*cmp)(const void *, const void *)): n elementos "
                  "de bytes bytes cada. cmp(a, b) > 0 diz que a vem depois de b. É o mesmo pedido de qsort.",
                  "Write void ordena(void *v, int n, int bytes, int (*cmp)(const void *, const void *)): n elements of "
                  "bytes bytes each. cmp(a, b) > 0 says that a comes after b. It is the same request qsort takes."},
        .hint = {"O elemento i começa em p + i * bytes. A bolha já está certa: é a troca que precisa levar todos os "
                 "bytes, com k < bytes.",
                 "Element i starts at p + i * bytes. The bubble is already right: it is the swap that must take all the "
                 "bytes, with k < bytes."},
        .starter = "void ordena(void *v, int n, int bytes,\n"
                   "            int (*cmp)(const void *,\n"
                   "                       const void *)) {\n"
                   "    char *p = v;\n"
                   "    for (int volta = 1; volta < n; volta++) {\n"
                   "        for (int i = 0; i + 1 < n; i++) {\n"
                   "            char *a = p + i * bytes;\n"
                   "            char *b = a + bytes;\n"
                   "            if (cmp(a, b) <= 0) {\n"
                   "                continue;\n"
                   "            }\n"
                   "            // Um int tem 4 bytes. E um rato?\n"
                   "            for (int k = 0; k < 4; k++) {\n"
                   "                char t = a[k];\n"
                   "                a[k] = b[k];\n"
                   "                b[k] = t;\n"
                   "            }\n"
                   "        }\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void ordena(void *v, int n, int bytes,\n"
                      "            int (*cmp)(const void *,\n"
                      "                       const void *)) {\n"
                      "    char *p = v;\n"
                      "    for (int turn = 1; turn < n; turn++) {\n"
                      "        for (int i = 0; i + 1 < n; i++) {\n"
                      "            char *a = p + i * bytes;\n"
                      "            char *b = a + bytes;\n"
                      "            if (cmp(a, b) <= 0) {\n"
                      "                continue;\n"
                      "            }\n"
                      "            // An int has 4 bytes. And a rat?\n"
                      "            for (int k = 0; k < 4; k++) {\n"
                      "                char t = a[k];\n"
                      "                a[k] = b[k];\n"
                      "                b[k] = t;\n"
                      "            }\n"
                      "        }\n"
                      "    }\n"
                      "}\n",
        .function = "ordena", FILES(comparador_files),
        .make = comparador_make, .expect = comparador_expect, .need = NEED_CALLBACK, .par = 750,
    },
};
