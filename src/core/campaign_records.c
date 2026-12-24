/* Act 7: texts walked and written by hand, and an array of structs. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* --- words in a text ---------------------------------------------------------- */

static const VmFile recado_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int palavras(char *s);\n"
                "int main(void) {\n"
                "    char s[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { s[i] = (char)ler(); }\n"
                "    printf(\"Palavras: %d\\n\", palavras(s));\n"
                "    return 0;\n"
                "}\n"},
};

static void recado_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 'o', 'i', ' ', 'e', 'u'}},      /* one space, two words */
        {4, {3, 'r', 'a', 't'}},                /* no space at all */
        {5, {4, 'a', ' ', ' ', 'b'}},           /* two spaces together */
        {5, {4, ' ', 'a', 'b', ' '}},           /* spaces at both ends */
        {1, {0}},                               /* nothing written */
        {3, {2, ' ', ' '}},                     /* only spaces */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = case_pick(rng, 5, 20);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 2) == 0 ? ' ' : case_pick(rng, 'a', 'z'));
    }
}

/* A word begins at a letter with no letter before it. */
static void recado_expect(const MissionInput *in, char *out, size_t size)
{
    int words = 0;
    for (int i = 1; i < in->count; i++) {
        words += in->v[i] != ' ' && (i == 1 || in->v[i - 1] == ' ');
    }
    snprintf(out, size, "Palavras: %d\n", words);
}

/* --- two texts into one ------------------------------------------------------- */

/* The badge comes full of '#', so a text without an end shows it. */
static const VmFile cracha_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void cracha(char *para, char *nome, char *setor);\n"
                "int main(void) {\n"
                "    char nome[12] = {0};\n"
                "    char setor[12] = {0};\n"
                "    char para[24];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { nome[i] = (char)ler(); }\n"
                "    n = ler();\n"
                "    for (int i = 0; i < n; i++) { setor[i] = (char)ler(); }\n"
                "    for (int i = 0; i < 23; i++) { para[i] = '#'; }\n"
                "    para[23] = 0;\n"
                "    cracha(para, nome, setor);\n"
                "    printf(\"[%s]\\n\", para);\n"
                "    return 0;\n"
                "}\n"},
};

static void cracha_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 'r', 'a', 't', 2, 'l', 'a'}},
        {4, {1, 'k', 1, 'z'}},
        {6, {1, 'a', 3, 'c', 'p', 'u'}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    for (int text = 0; text < 2; text++) {
        const int n = case_pick(rng, 1, 8);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 'a', 'z'));
        }
    }
}

static void cracha_expect(const MissionInput *in, char *out, size_t size)
{
    char text[2][MISSION_INPUTS] = {{0}};
    int at = 0;
    for (int k = 0; k < 2; k++) {
        const int n = in->v[at++];
        for (int i = 0; i < n; i++) {
            text[k][i] = (char)in->v[at++];
        }
    }
    snprintf(out, size, "[%s@%s]\n", text[0], text[1]);
}

/* --- an array of structs ------------------------------------------------------ */

static const VmFile turma_files[] = {
    {"rato.h", "struct Rato {\n"
               "    int id;\n"
               "    int fome;\n"
               "};\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"rato.h\"\n"
                "struct Rato *faminto(struct Rato *t, int n);\n"
                "int main(void) {\n"
                "    struct Rato t[10];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        t[i].id = ler();\n"
                "        t[i].fome = ler();\n"
                "    }\n"
                "    // Quem a função devolver come agora.\n"
                "    struct Rato *r = faminto(t, n);\n"
                "    printf(\"Come: %d\\n\", r->id);\n"
                "    r->fome = 0;\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", t[i].fome); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void turma_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 11, 2, 12, 9, 13, 5}},
        {5, {2, 21, 4, 22, 4}},        /* a tie: the first in line */
        {3, {1, 31, 0}},
        {7, {3, 41, 8, 42, 1, 43, 3}}, /* already the first */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = case_pick(rng, 2, 8);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, 10 * (k + 1) + case_pick(rng, 0, 9));
        case_add(in, case_pick(rng, 0, 9));
    }
}

static void turma_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t hunger[MISSION_INPUTS];
    const int n = in->v[0];
    int who = 0;
    for (int i = 0; i < n; i++) {
        hunger[i] = in->v[2 + 2 * i];
        who = hunger[i] > hunger[who] ? i : who;
    }
    hunger[who] = 0;
    const int used = snprintf(out, size, "Come: %d\n", (int)in->v[1 + 2 * who]);
    case_print(hunger, n, out + used, size - (size_t)used);
}

/* --- the list ----------------------------------------------------------------- */

const Mission record_missions[RECORD_MISSIONS] = {
    {
        .id = "recado", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Palavras no recado", "Words in the note"},
        .brief = {"Escreva int palavras(char *s): quantas palavras há no texto s? Palavra é um trecho sem espaço. Pode haver espaços "
                  "seguidos, no começo e no fim, e o texto pode vir vazio.",
                  "Write int palavras(char *s): how many words are in the text s? A word is a stretch with no space. There may be "
                  "spaces in a row, at the start and at the end, and the text may come empty."},
        .hint = {"Uma palavra começa em s[i] quando s[i] não é espaço e i é 0 ou s[i - 1] é espaço. Conte esses começos.",
                 "A word starts at s[i] when s[i] is not a space and i is 0 or s[i - 1] is a space. Count those starts."},
        .starter = "int palavras(char *s) {\n"
                   "    int total = 0;\n"
                   "\n"
                   "    // O texto acaba na casa que vale 0.\n"
                   "    for (int i = 0; s[i] != 0; i++) {\n"
                   "        // Conta os espaços. Dois seguidos\n"
                   "        // separam mesmo duas palavras?\n"
                   "        if (s[i] == ' ') {\n"
                   "            total++;\n"
                   "        }\n"
                   "    }\n"
                   "    return total + 1;\n"
                   "}\n",
        .starter_en = "int palavras(char *s) {\n"
                      "    int total = 0;\n"
                      "\n"
                      "    // The text ends at the cell that is 0.\n"
                      "    for (int i = 0; s[i] != 0; i++) {\n"
                      "        // Counts the spaces. Do two in a row\n"
                      "        // really part two words?\n"
                      "        if (s[i] == ' ') {\n"
                      "            total++;\n"
                      "        }\n"
                      "    }\n"
                      "    return total + 1;\n"
                      "}\n",
        .function = "palavras", FILES(recado_files),
        .make = recado_make, .expect = recado_expect, .par = 260,
    },
    {
        .id = "cracha", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"O crachá do rato", "The rat's badge"},
        .brief = {"Escreva void cracha(char *para, char *nome, char *setor): monta em para o texto nome@setor, como rat@lab. "
                  "para já existe, tem lugar de sobra e vem cheio de '#'.",
                  "Write void cracha(char *para, char *nome, char *setor): it puts together in para the text nome@setor, like "
                  "rat@lab. para already exists, has room to spare and comes full of '#'."},
        .hint = {"Depois da última letra copiada, para[k] = 0; é esse zero que diz onde o texto novo acaba.",
                 "After the last letter copied, para[k] = 0; that zero is what tells where the new text ends."},
        .starter = "void cracha(char *para, char *nome, char *setor) {\n"
                   "    int k = 0;\n"
                   "\n"
                   "    for (int i = 0; nome[i] != 0; i++) {\n"
                   "        para[k] = nome[i];\n"
                   "        k++;\n"
                   "    }\n"
                   "    para[k] = '@';\n"
                   "    k++;\n"
                   "    for (int i = 0; setor[i] != 0; i++) {\n"
                   "        para[k] = setor[i];\n"
                   "        k++;\n"
                   "    }\n"
                   "    // As letras estão lá. Como quem lê\n"
                   "    // sabe onde o texto acaba?\n"
                   "}\n",
        .starter_en = "void cracha(char *para, char *nome, char *setor) {\n"
                      "    int k = 0;\n"
                      "\n"
                      "    for (int i = 0; nome[i] != 0; i++) {\n"
                      "        para[k] = nome[i];\n"
                      "        k++;\n"
                      "    }\n"
                      "    para[k] = '@';\n"
                      "    k++;\n"
                      "    for (int i = 0; setor[i] != 0; i++) {\n"
                      "        para[k] = setor[i];\n"
                      "        k++;\n"
                      "    }\n"
                      "    // The letters are there. How does a\n"
                      "    // reader know where the text ends?\n"
                      "}\n",
        .function = "cracha", FILES(cracha_files),
        .make = cracha_make, .expect = cracha_expect, .par = 330,
    },
    {
        .id = "turma", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Quem come primeiro", "Who eats first"},
        .brief = {"t é um vetor de n fichas. Escreva struct Rato *faminto(struct Rato *t, int n): devolve o endereço da ficha com mais "
                  "fome; no empate, a primeira da fila. teste.c dá comida a quem você apontar.",
                  "t is an array of n records. Write struct Rato *faminto(struct Rato *t, int n): it returns the address of the record "
                  "with the most fome (hunger); in a tie, the first in line. teste.c feeds whoever you point at."},
        .hint = {"Guarde um endereço, não uma cópia: struct Rato *pior = &t[0]; e, no if, pior = &t[i];",
                 "Keep an address, not a copy: struct Rato *worst = &t[0]; and, in the if, worst = &t[i];"},
        .starter = "#include \"rato.h\"\n"
                   "\n"
                   "// Em rato.h: id e fome.\n"
                   "struct Rato *faminto(struct Rato *t, int n) {\n"
                   "    struct Rato pior = t[0];\n"
                   "\n"
                   "    for (int i = 1; i < n; i++) {\n"
                   "        if (t[i].fome > pior.fome) {\n"
                   "            pior = t[i];\n"
                   "        }\n"
                   "    }\n"
                   "    // pior é uma cópia, e só vive aqui.\n"
                   "    // Onde está a ficha de verdade?\n"
                   "    return &pior;\n"
                   "}\n",
        .starter_en = "#include \"rato.h\"\n"
                      "\n"
                      "// In rato.h: id and fome (hunger).\n"
                      "struct Rato *faminto(struct Rato *t, int n) {\n"
                      "    struct Rato worst = t[0];\n"
                      "\n"
                      "    for (int i = 1; i < n; i++) {\n"
                      "        if (t[i].fome > worst.fome) {\n"
                      "            worst = t[i];\n"
                      "        }\n"
                      "    }\n"
                      "    // worst is a copy, and lives only here.\n"
                      "    // Where is the real record?\n"
                      "    return &worst;\n"
                      "}\n",
        .function = "faminto", FILES(turma_files),
        .make = turma_make, .expect = turma_expect, .par = 170,
    },
};
