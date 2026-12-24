/* Texts: where one ends, a char * that walks through it, and char **, a
 * row of texts or the address of somebody's text. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

static void add_text(MissionInput *in, const char *s)
{
    case_add(in, (int32_t)strlen(s));
    for (; *s != 0; s++) {
        case_add(in, *s);
    }
}

/* n letters, and one in every few is a gap. */
static void add_drawn(MissionInput *in, uint32_t *rng, int n, char gap)
{
    case_add(in, n);
    for (int i = 0; i < n; i++) {
        case_add(in, case_pick(rng, 0, 3) == 0 ? gap : case_pick(rng, 'a', 'z'));
    }
}

/* --- where it ends --------------------------------------------------------------- */

static const VmFile tamanho_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int tamanho(char s[]);\n"
                "int main(void) {\n"
                "    char s[24];\n"
                "    for (int i = 0; i < 24; i++) { s[i] = '#'; } // restos\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { s[i] = (char)ler(); }\n"
                "    s[n] = '\\0';\n"
                "    printf(\"[%s] Letras: %d\\n\", s, tamanho(s));\n"
                "    return 0;\n"
                "}\n"},
};

static void tamanho_make(int i, uint32_t *rng, MissionInput *in)
{
    static const char *const cases[] = {"rato", "", "a", "oi rato"};
    if (i < (int)(sizeof cases / sizeof cases[0])) {
        add_text(in, cases[i]);
    } else {
        add_drawn(in, rng, case_pick(rng, 2, 20), ' ');
    }
}

static void tamanho_expect(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    snprintf(out, size, "[%s] Letras: %d\n", s, (int)in->v[0]);
}

/* --- walking and changing --------------------------------------------------------- */

static const VmFile grita_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void grita(char *s);\n"
                "int main(void) {\n"
                "    char s[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { s[i] = (char)ler(); }\n"
                "    grita(s);\n"
                "    printf(\"[%s]\\n\", s);\n"
                "    return 0;\n"
                "}\n"},
};

static void grita_make(int i, uint32_t *rng, MissionInput *in)
{
    static const char *const cases[] = {"fogo no 7", "Rato", "", "az AZ 09"};
    static const char gaps[] = " 7KZ";
    if (i < (int)(sizeof cases / sizeof cases[0])) {
        add_text(in, cases[i]);
    } else {
        add_drawn(in, rng, case_pick(rng, 2, 18), gaps[case_pick(rng, 0, 3)]);
    }
}

static void grita_expect(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    for (char *p = s; *p != 0; p++) {
        *p = *p >= 'a' && *p <= 'z' ? (char)(*p - 'a' + 'A') : *p;
    }
    snprintf(out, size, "[%s]\n", s);
}

/* --- an address inside a text ------------------------------------------------------ */

static const VmFile depois_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "char *depois(char *s, char c);\n"
                "int main(void) {\n"
                "    char s[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { s[i] = (char)ler(); }\n"
                "    char *p = depois(s, '@');\n"
                "    if (p == NULL) {\n"
                "        printf(\"nada\\n\");\n"
                "    } else {\n"
                "        printf(\"[%s]\\n\", p);\n"
                "    }\n"
                "    return 0;\n"
                "}\n"},
};

static void depois_make(int i, uint32_t *rng, MissionInput *in)
{
    static const char *const cases[] = {"rat@lab", "rato", "fim@", "a@b@c", ""};
    if (i < (int)(sizeof cases / sizeof cases[0])) {
        add_text(in, cases[i]);
    } else {
        add_drawn(in, rng, case_pick(rng, 2, 14), '@');
    }
}

static void depois_expect(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    const char *at = strchr(s, '@');
    if (at == NULL) {
        snprintf(out, size, "nada\n");
    } else {
        snprintf(out, size, "[%s]\n", at + 1);
    }
}

/* --- a row of texts ----------------------------------------------------------------- */

/* The tests draw names from this list by number: the same in teste.c. */
#define NAMES "\"bit\", \"caco\", \"nina\", \"ra\", \"rato\", \"rita\", \"zeca\""
static const char *const names[CASE_NAMES] = {"bit", "caco", "nina", "ra", "rato", "rita", "zeca"};

const char *case_name(int32_t which)
{
    return names[which];
}

static const VmFile nomes_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int acha(char **nomes, int n, char *alvo);\n"
                "int main(void) {\n"
                "    char *todos[] = {" NAMES "};\n"
                "    char *nomes[8];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { nomes[i] = todos[ler()]; }\n"
                "    char alvo[8] = {0};\n"
                "    int letras = ler();\n"
                "    for (int i = 0; i < letras; i++) { alvo[i] = (char)ler(); }\n"
                "    printf(\"%s: %d\\n\", alvo, acha(nomes, n, alvo));\n"
                "    return 0;\n"
                "}\n"},
};

static void nomes_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {2, 5, 0, 3, 'b', 'i', 't'}},
        {5, {1, 4, 2, 'r', 'a'}},       /* the start of a name is not the name */
        {7, {3, 3, 0, 3, 2, 'r', 'a'}}, /* twice: the first */
        {6, {1, 0, 3, 'n', 'a', 'o'}},  /* nobody */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    case_list(in, rng, case_pick(rng, 2, 7), 0, CASE_NAMES - 1);
    add_text(in, names[case_pick(rng, 0, CASE_NAMES - 1)]);
}

static void nomes_expect(const MissionInput *in, char *out, size_t size)
{
    const int n = in->v[0];
    char wanted[MISSION_INPUTS];
    case_text(in, n + 1, wanted);
    int at = -1;
    for (int i = n - 1; i >= 0; i--) {
        at = strcmp(names[in->v[1 + i]], wanted) == 0 ? i : at;
    }
    snprintf(out, size, "%s: %d\n", wanted, at);
}

/* --- the address of somebody's text --------------------------------------------------- */

static const VmFile batismo_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include <string.h>\n"
                "void rebatiza(char **nome, char *novo);\n"
                "int main(void) {\n"
                "    char *nome = malloc(5);\n"
                "    strcpy(nome, \"rato\");\n"
                "    int vezes = ler();\n"
                "    for (int k = 0; k < vezes; k++) {\n"
                "        char novo[12] = {0};\n"
                "        int n = ler();\n"
                "        for (int i = 0; i < n; i++) { novo[i] = (char)ler(); }\n"
                "        rebatiza(&nome, novo);\n"
                "        for (int i = 0; i < n; i++) { novo[i] = '#'; } // novo some\n"
                "        printf(\"[%s]\\n\", nome);\n"
                "    }\n"
                "    free(nome);\n"
                "    return 0;\n"
                "}\n"},
};

static void batismo_make(int i, uint32_t *rng, MissionInput *in)
{
    const int times = i == 0 ? 1 : i == 1 ? 2 : case_pick(rng, 0, 3);
    case_add(in, times);
    for (int k = 0; k < times; k++) {
        if (i == 0) {
            add_text(in, "roedor");
        } else {
            const int n = i == 1 ? 3 - 2 * k : case_pick(rng, 1, 6);
            case_add(in, n);
            for (int c = 0; c < n; c++) {
                case_add(in, case_pick(rng, 'a', 'z'));
            }
        }
    }
}

static void batismo_expect(const MissionInput *in, char *out, size_t size)
{
    size_t used = 0;
    int at = 1;
    out[0] = 0;
    for (int k = 0; k < in->v[0]; k++) {
        char s[MISSION_INPUTS];
        at = case_text(in, at, s);
        used += (size_t)snprintf(out + used, size - used, "[%s]\n", s);
    }
}

/* --- putting the texts in order --------------------------------------------------------- */

static const VmFile chamada_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void ordena(char **nomes, int n);\n"
                "int main(void) {\n"
                "    char *todos[] = {" NAMES "};\n"
                "    char *nomes[12];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { nomes[i] = todos[ler()]; }\n"
                "    ordena(nomes, n);\n"
                "    for (int i = 0; i < n; i++) { printf(\"%s \", nomes[i]); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void chamada_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 5, 1}}, {4, {3, 4, 3, 0}}, {2, {1, 6}}, {5, {4, 6, 5, 2, 0}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 8), 0, CASE_NAMES - 1);
    }
}

/* The list is in alphabetical order: ordering the numbers orders the names. */
static void chamada_expect(const MissionInput *in, char *out, size_t size)
{
    size_t used = 0;
    for (int32_t name = 0; name < CASE_NAMES; name++) {
        for (int i = 1; i < in->count; i++) {
            if (in->v[i] == name) {
                used += (size_t)snprintf(out + used, size - used, "%s ", names[name]);
            }
        }
    }
    snprintf(out + used, size - used, "\n");
}

/* --- a line into words ------------------------------------------------------------------- */

static const VmFile comando_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int separa(char *linha, char **partes);\n"
                "int main(void) {\n"
                "    char linha[24] = {0};\n"
                "    char *partes[24];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { linha[i] = (char)ler(); }\n"
                "    int argc = separa(linha, partes);\n"
                "    printf(\"argc=%d\\n\", argc);\n"
                "    for (int i = 0; i < argc; i++) {\n"
                "        printf(\"argv[%d]=%s\\n\", i, partes[i]);\n"
                "    }\n"
                "    return 0;\n"
                "}\n"},
};

static void comando_make(int i, uint32_t *rng, MissionInput *in)
{
    static const char *const cases[] = {"ls arena", "edit bot.c 7", "log", "cd  arena", " build ", "", "  "};
    if (i < (int)(sizeof cases / sizeof cases[0])) {
        add_text(in, cases[i]);
    } else {
        add_drawn(in, rng, case_pick(rng, 3, 20), ' ');
    }
}

static void comando_expect(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS], rest[256] = "";
    int count = 0;
    size_t used = 0;
    case_text(in, 0, s);
    for (char *word = strtok(s, " "); word != NULL; word = strtok(NULL, " ")) {
        used += (size_t)snprintf(rest + used, sizeof rest - used, "argv[%d]=%s\n", count++, word);
    }
    snprintf(out, size, "argc=%d\n%s", count, rest);
}

/* --- the list ------------------------------------------------------------------------------ */

const Mission text_missions[TEXT_MISSIONS] = {
    {
        .id = "tamanho", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"Onde o texto acaba", "Where the text ends"},
        .brief = {"Um texto é um vetor de char que acaba numa casa de valor 0, escrita '\\0'. Escreva int tamanho(char s[]): quantas "
                  "letras vêm antes dela. s tem 24 casas, e depois do 0 sobram restos: '#'.",
                  "A text is an array of char that ends in a cell worth 0, written '\\0'. Write int tamanho(char s[]): how many letters "
                  "come before it. s has 24 cells, and after the 0 there are leftovers: '#'."},
        .hint = {"Ande enquanto a casa não é o fim: while (s[n] != '\\0') { n++; } O n em que parou é a resposta.",
                 "Walk while the cell is not the end: while (s[n] != '\\0') { n++; } The n where it stops is the answer."},
        .starter = "int tamanho(char s[]) {\n"
                   "    int n = 0;\n"
                   "\n"
                   "    // Olha as 24 casas. O texto usa todas?\n"
                   "    for (int i = 0; i < 24; i++) {\n"
                   "        if (s[i] != '\\0') {\n"
                   "            n++;\n"
                   "        }\n"
                   "    }\n"
                   "    return n;\n"
                   "}\n",
        .starter_en = "int tamanho(char s[]) {\n"
                      "    int n = 0;\n"
                      "\n"
                      "    // Looks at 24 cells. Are all of them text?\n"
                      "    for (int i = 0; i < 24; i++) {\n"
                      "        if (s[i] != '\\0') {\n"
                      "            n++;\n"
                      "        }\n"
                      "    }\n"
                      "    return n;\n"
                      "}\n",
        .function = "tamanho", FILES(tamanho_files),
        .make = tamanho_make, .expect = tamanho_expect, .par = 260,
    },
    {
        .id = "grita", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"O alto-falante", "The loudspeaker"},
        .brief = {"Escreva void grita(char *s): troca cada letra de a a z pela maiúscula, no próprio texto. O resto fica como está. "
                  "s aponta para a primeira letra; s++ passa para a próxima.",
                  "Write void grita(char *s): it changes each letter from a to z into its capital, in the text itself. The rest stays as "
                  "it is. s points at the first letter; s++ goes to the next one."},
        .hint = {"c é uma cópia da letra. Escreva onde ela mora: *s = *s - 'a' + 'A';",
                 "c is a copy of the letter. Write where it lives: *s = *s - 'a' + 'A';"},
        .starter = "void grita(char *s) {\n"
                   "    while (*s != '\\0') {\n"
                   "        char c = *s;\n"
                   "        if (c >= 'a' && c <= 'z') {\n"
                   "            // A distância entre as duas é fixa.\n"
                   "            c = c - 'a' + 'A';\n"
                   "        }\n"
                   "        // c mudou. E o texto?\n"
                   "        s++;\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void grita(char *s) {\n"
                      "    while (*s != '\\0') {\n"
                      "        char c = *s;\n"
                      "        if (c >= 'a' && c <= 'z') {\n"
                      "            // The two are always as far apart.\n"
                      "            c = c - 'a' + 'A';\n"
                      "        }\n"
                      "        // c changed. Did the text?\n"
                      "        s++;\n"
                      "    }\n"
                      "}\n",
        .function = "grita", FILES(grita_files),
        .make = grita_make, .expect = grita_expect, .par = 330,
    },
    {
        .id = "depois", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"Depois da arroba", "After the at sign"},
        .brief = {"Escreva char *depois(char *s, char c): devolve o endereço da letra que vem logo depois do primeiro c. Se c não está "
                  "no texto, devolve NULL. Em rat@lab, com '@', o texto que começa ali é lab.",
                  "Write char *depois(char *s, char c): it returns the address of the letter right after the first c. If c is not in the "
                  "text, it returns NULL. In rat@lab, with '@', the text that starts there is lab."},
        .hint = {"Ande enquanto *s não é '\\0'. Se *s == c, return s + 1; Se o laço acabou, c não estava lá: return NULL;",
                 "Walk while *s is not '\\0'. If *s == c, return s + 1; If the loop ended, c was not there: return NULL;"},
        .starter = "#include <stddef.h>\n"
                   "\n"
                   "char *depois(char *s, char c) {\n"
                   "    while (*s != '\\0' && *s != c) {\n"
                   "        s++;\n"
                   "    }\n"
                   "    // Parou em c, depois dele, ou no fim?\n"
                   "    return s;\n"
                   "}\n",
        .starter_en = "#include <stddef.h>\n"
                      "\n"
                      "char *depois(char *s, char c) {\n"
                      "    while (*s != '\\0' && *s != c) {\n"
                      "        s++;\n"
                      "    }\n"
                      "    // Did it stop at c, after it, or at the end?\n"
                      "    return s;\n"
                      "}\n",
        .function = "depois", FILES(depois_files),
        .make = depois_make, .expect = depois_expect, .par = 110,
    },
    {
        .id = "nomes", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"O nome na lista", "The name on the list"},
        .brief = {"nomes é uma fila de n textos: cada casa guarda um char *, e por isso o tipo é char **. Escreva int acha(char **nomes, "
                  "int n, char *alvo): a casa do primeiro texto igual a alvo, ou -1.",
                  "nomes is a row of n texts: each cell keeps a char *, and so the type is char **. Write int acha(char **nomes, int n, "
                  "char *alvo): the cell of the first text equal to alvo, or -1."},
        .hint = {"== compara dois endereços. Para comparar as letras: strcmp(nomes[i], alvo) == 0, com #include <string.h>.",
                 "== compares two addresses. To compare the letters: strcmp(nomes[i], alvo) == 0, with #include <string.h>."},
        .starter = "int acha(char **nomes, int n, char *alvo) {\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        // nomes[i] e alvo são endereços.\n"
                   "        // O que este == compara?\n"
                   "        if (nomes[i] == alvo) {\n"
                   "            return i;\n"
                   "        }\n"
                   "    }\n"
                   "    return -1;\n"
                   "}\n",
        .starter_en = "int acha(char **nomes, int n, char *alvo) {\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        // nomes[i] and alvo are addresses.\n"
                      "        // What does this == compare?\n"
                      "        if (nomes[i] == alvo) {\n"
                      "            return i;\n"
                      "        }\n"
                      "    }\n"
                      "    return -1;\n"
                      "}\n",
        .function = "acha", FILES(nomes_files),
        .make = nomes_make, .expect = nomes_expect, .par = 170,
    },
    {
        .id = "batismo", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"Um nome novo", "A new name"},
        .brief = {"Escreva void rebatiza(char **nome, char *novo): *nome é um texto que veio do malloc. Troque-o por uma cópia de novo, "
                  "num bloco do tamanho certo, e devolva o antigo. Quem chamou apaga novo logo em seguida.",
                  "Write void rebatiza(char **nome, char *novo): *nome is a text that came from malloc. Replace it with a copy of novo, in "
                  "a block of the right size, and give the old one back. The caller erases novo right after."},
        .hint = {"free(*nome); *nome = malloc(strlen(novo) + 1); strcpy(*nome, novo); O + 1 é a casa do '\\0'.",
                 "free(*nome); *nome = malloc(strlen(novo) + 1); strcpy(*nome, novo); The + 1 is the cell of the '\\0'."},
        .starter = "#include <stdlib.h>\n"
                   "#include <string.h>\n"
                   "\n"
                   "void rebatiza(char **nome, char *novo) {\n"
                   "    // Isto copia o texto ou o endereço?\n"
                   "    // E o bloco antigo, com quem fica?\n"
                   "    *nome = novo;\n"
                   "}\n",
        .starter_en = "#include <stdlib.h>\n"
                      "#include <string.h>\n"
                      "\n"
                      "void rebatiza(char **nome, char *novo) {\n"
                      "    // Does this copy the text or the address?\n"
                      "    // And the old block, who keeps it?\n"
                      "    *nome = novo;\n"
                      "}\n",
        FILES(batismo_files),
        .make = batismo_make, .expect = batismo_expect, .need = NEED_HEAP, .par = 330,
    },
    {
        .id = "chamada", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"A chamada em ordem", "The roll call in order"},
        .brief = {"Escreva void ordena(char **nomes, int n): deixa os n textos em ordem alfabética. Nenhuma letra sai do lugar: quem "
                  "troca de casa são os endereços. A função troca do começo não troca nada.",
                  "Write void ordena(char **nomes, int n): it leaves the n texts in alphabetical order. No letter moves: what changes "
                  "cells are the addresses. The function swap you start with swaps nothing."},
        .hint = {"Para trocar dois char *, a função precisa do endereço de cada um: troca(char **a, char **b), chamada com &nomes[j].",
                 "To swap two char *, the function needs the address of each: swap(char **a, char **b), called with &nomes[j]."},
        .starter = "#include <string.h>\n"
                   "\n"
                   "// Recebe duas cópias de endereços.\n"
                   "void troca(char *a, char *b) {\n"
                   "    char *t = a;\n"
                   "    a = b;\n"
                   "    b = t;\n"
                   "}\n"
                   "\n"
                   "void ordena(char **nomes, int n) {\n"
                   "    for (int i = 0; i < n - 1; i++) {\n"
                   "        for (int j = 0; j < n - 1 - i; j++) {\n"
                   "            if (strcmp(nomes[j],\n"
                   "                       nomes[j + 1]) > 0) {\n"
                   "                troca(nomes[j], nomes[j + 1]);\n"
                   "            }\n"
                   "        }\n"
                   "    }\n"
                   "}\n",
        .starter_en = "#include <string.h>\n"
                      "\n"
                      "// Gets two copies of addresses.\n"
                      "void swap(char *a, char *b) {\n"
                      "    char *t = a;\n"
                      "    a = b;\n"
                      "    b = t;\n"
                      "}\n"
                      "\n"
                      "void ordena(char **nomes, int n) {\n"
                      "    for (int i = 0; i < n - 1; i++) {\n"
                      "        for (int j = 0; j < n - 1 - i; j++) {\n"
                      "            if (strcmp(nomes[j],\n"
                      "                       nomes[j + 1]) > 0) {\n"
                      "                swap(nomes[j], nomes[j + 1]);\n"
                      "            }\n"
                      "        }\n"
                      "    }\n"
                      "}\n",
        .function = "ordena", FILES(chamada_files),
        .make = chamada_make, .expect = chamada_expect, .par = 420,
    },
    {
        .id = "comando", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"A linha de comando", "The command line"},
        .brief = {"Todo terminal faz isto antes de chamar main(int argc, char **argv). Escreva int separa(char *linha, char **partes): "
                  "corta linha nos espaços, põe em partes o endereço de cada palavra e devolve quantas são.",
                  "Every terminal does this before calling main(int argc, char **argv). Write int separa(char *linha, char **partes): it "
                  "cuts linha at the spaces, puts in partes the address of each word and returns how many there are."},
        .hint = {"Todo espaço vira '\\0'. Uma palavra começa numa letra que vem no início da linha ou logo depois de um '\\0'.",
                 "Every space becomes '\\0'. A word starts at a letter that is first in the line or comes right after a '\\0'."},
        .starter = "int separa(char *linha, char **partes) {\n"
                   "    int n = 0;\n"
                   "\n"
                   "    partes[n] = linha;\n"
                   "    n++;\n"
                   "    for (char *p = linha; *p != '\\0'; p++) {\n"
                   "        if (*p == ' ') {\n"
                   "            // A palavra acaba aqui.\n"
                   "            // Como o printf vai saber?\n"
                   "            partes[n] = p + 1;\n"
                   "            n++;\n"
                   "        }\n"
                   "    }\n"
                   "    return n;\n"
                   "}\n",
        .starter_en = "int separa(char *linha, char **partes) {\n"
                      "    int n = 0;\n"
                      "\n"
                      "    partes[n] = linha;\n"
                      "    n++;\n"
                      "    for (char *p = linha; *p != '\\0'; p++) {\n"
                      "        if (*p == ' ') {\n"
                      "            // The word ends here.\n"
                      "            // How will printf know?\n"
                      "            partes[n] = p + 1;\n"
                      "            n++;\n"
                      "        }\n"
                      "    }\n"
                      "    return n;\n"
                      "}\n",
        .function = "separa", FILES(comando_files),
        .make = comando_make, .expect = comando_expect, .par = 330,
    },
};
