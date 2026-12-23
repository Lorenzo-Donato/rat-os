#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* Act 7: data structures. Each mission has a piece missing from one, and
 * a job for which it is the short way. Any other way that gives the right
 * answer passes too; it only takes more steps. */

/* --- strings ------------------------------------------------------------------ */

/* Two names, letter by letter: the length, then each letter. */
static void apelido_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {2, 'a', 'b', 2, 'a', 'c'}},           /* the last letter decides */
        {6, {2, 'b', 'b', 2, 'b', 'a'}},
        {7, {2, 'r', 'a', 3, 'r', 'a', 't'}},      /* one is the start of the other */
        {8, {3, 'r', 'a', 't', 3, 'r', 'a', 't'}}, /* the same name */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    char first[9];
    int n = case_pick(rng, 1, 8);
    n = n < 1 ? 1 : n > 8 ? 8 : n; /* the helper's range, said out loud for the analyzer */
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        first[k] = (char)case_pick(rng, 'a', 'd');
        case_add(in, first[k]);
    }
    int m = case_pick(rng, 0, 5) == 0 ? n : case_pick(rng, 1, 8);
    m = m < 1 ? 1 : m > 8 ? 8 : m;
    case_add(in, m);
    for (int k = 0; k < m; k++) {
        int c = k < n && case_pick(rng, 0, 2) > 0 ? first[k] : case_pick(rng, 'a', 'd');
        case_add(in, c);
    }
}

/* Reads the two names and says who comes first: 1, 2, or 0 for equal. */
static void apelido_expect(const MissionInput *in, char *out, size_t size)
{
    /* Validate both counted strings before indexing or copying either. */
    enum { MAX_NAME = 8 };
    char a[MAX_NAME + 1] = {0}, b[MAX_NAME + 1] = {0};
    if (!size) return;
    out[0] = 0;
    if (in->count < 2 || in->count > MISSION_INPUTS) return;
    int n = in->v[0];
    if (n < 0 || n > MAX_NAME || n + 2 > in->count) return;
    int m = in->v[n + 1];
    if (m < 0 || m > MAX_NAME || n + m + 2 != in->count) return;
    for (int i = 0; i < n; i++) a[i] = (char)in->v[i + 1];
    for (int i = 0; i < m; i++) b[i] = (char)in->v[n + 2 + i];
    int order = strcmp(a, b);
    snprintf(out, size, "%d\n", order < 0 ? 1 : order > 0 ? 2 : 0);
}

/* --- structs ------------------------------------------------------------------ */

/* A rat's record: life, hunger, and the doses it takes. */
static void ficha_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {30, 5, 1, 10}},
        {5, {20, 0, 2, 5, 7}},
        {4, {10, 1, 1, 4}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    case_add(in, case_pick(rng, 10, 50));
    case_add(in, case_pick(rng, 0, 5));
    int n = case_pick(rng, 1, 4);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 1, 15));
    }
}

static void ficha_expect(const MissionInput *in, char *out, size_t size)
{
    int vida = in->v[0];
    int fome = in->v[1];
    int n = in->v[2];
    for (int i = 0; i < n && 3 + i < in->count; i++) {
        vida += in->v[3 + i];
        if (fome > 0) {
            fome--;
        }
    }
    snprintf(out, size, "Vida: %d Fome: %d\n", vida, fome);
}

/* --- the list ----------------------------------------------------------------- */

const Mission structure_missions[STRUCTURE_MISSIONS] = {
    {
        .id = "apelido", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"O apelido do rato", "The rat's nickname"},
        .brief = {"Leia dois nomes, letra por letra: o tamanho e as letras. Mostre 1 se o primeiro vem antes no dicionário, "
                  "2 se o segundo vem antes, e 0 se são iguais.",
                  "Read two names, letter by letter: the length and the letters. Print 1 if the first comes first in the "
                  "dictionary, 2 if the second does, and 0 if they are the same."},
        .hint = {"strcmp(a, b) devolve negativo se a vem antes, positivo se depois, e 0 se são iguais.",
                 "strcmp(a, b) returns negative if a comes first, positive if after, and 0 if they are equal."},
        .starter = "#include <stdio.h>\n"
                   "#include <string.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    char a[12];\n"
                   "    char b[12];\n"
                   "    int n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        a[i] = (char)ler();\n"
                   "    }\n"
                   "    a[n] = 0;\n"
                   "    n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        b[i] = (char)ler();\n"
                   "    }\n"
                   "    b[n] = 0;\n"
                   "    // Quem vem primeiro?\n"
                   "    if (strcmp(a, b) < 0) {\n"
                   "        printf(\"1\\n\");\n"
                   "    } else {\n"
                   "        printf(\"2\\n\");\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "#include <string.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    char first[12];\n"
                      "    char second[12];\n"
                      "    int n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        first[i] = (char)ler();\n"
                      "    }\n"
                      "    first[n] = 0;\n"
                      "    n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        second[i] = (char)ler();\n"
                      "    }\n"
                      "    second[n] = 0;\n"
                      "    // Which name comes first?\n"
                      "    if (strcmp(first, second) < 0) {\n"
                      "        printf(\"1\\n\");\n"
                      "    } else {\n"
                      "        printf(\"2\\n\");\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = apelido_make, .expect = apelido_expect, .par = 200,
    },
    {
        .id = "ficha", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"A ficha do rato", "The rat's record"},
        .brief = {"Leia a vida e a fome de um rato e n doses. Cada dose soma à vida e tira 1 da fome, que não fica negativa. "
                  "Mostre a ficha no fim: \"Vida: 42 Fome: 3\".",
                  "Read a rat's health and hunger and n doses. Each dose adds to health and takes 1 from hunger, which never "
                  "goes negative. Print the record at the end: \"Vida: 42 Fome: 3\"."},
        .hint = {"`*r` é a struct inteira, e atribuí-la copia. A função mudou a cópia: use `r->vida`.",
                 "`*r` is the whole struct, and assigning it copies. The function changed the copy: use `r->hp`."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "struct Rato {\n"
                   "    int vida;\n"
                   "    int fome;\n"
                   "};\n"
                   "\n"
                   "// A cura muda a ficha do rato?\n"
                   "void cura(struct Rato *r, int dose) {\n"
                   "    struct Rato copia = *r;\n"
                   "    copia.vida += dose;\n"
                   "    if (copia.fome > 0) {\n"
                   "        copia.fome--;\n"
                   "    }\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    struct Rato r;\n"
                   "    r.vida = ler();\n"
                   "    r.fome = ler();\n"
                   "    int n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        cura(r, ler());\n"
                   "    }\n"
                   "    printf(\"Vida: %d Fome: %d\\n\", r.vida, r.fome);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "struct Rat {\n"
                      "    int hp;\n"
                      "    int hunger;\n"
                      "};\n"
                      "\n"
                      "// Does heal modify the rat's record?\n"
                      "void heal(struct Rat *r, int dose) {\n"
                      "    struct Rat copy = *r;\n"
                      "    copy.hp += dose;\n"
                      "    if (copy.hunger > 0) {\n"
                      "        copy.hunger--;\n"
                      "    }\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    struct Rat r;\n"
                      "    r.hp = ler();\n"
                      "    r.hunger = ler();\n"
                      "    int n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        heal(r, ler());\n"
                      "    }\n"
                      "    printf(\"Vida: %d Fome: %d\\n\", r.hp, r.hunger);\n"
                      "    return 0;\n"
                      "}\n",
        .make = ficha_make, .expect = ficha_expect, .par = 200,
    },
};
