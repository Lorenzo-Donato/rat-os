/* Act 11, on the shell: the line, its words and the table of commands of the
 * RatKernel. Like the rest of the act, what passes here is compiled for
 * QEMU as it is (see src/kernel). */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/kernel_shell.h"

/* --- edita -------------------------------------------------------------------- */

static const VmFile edita_files[] = {
    {"comandos.h", "#pragma once\n"
                   "enum { APAGA = 8 };\n"
                   "int edita(char *linha, int n, int max, char c);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"comandos.h\"\n"
                "int main(void) {\n"
                "    char linha[32];\n"
                "    for (int i = 0; i < 32; i++) { linha[i] = '#'; }\n"
                "    linha[0] = 0;\n"
                "    int max = ler();\n"
                "    int teclas = ler();\n"
                "    int n = 0;\n"
                "    for (int i = 0; i < teclas; i++) { n = edita(linha, n, max, (char)ler()); }\n"
                "    int mostra = 0;\n"
                "    printf(\"[\");\n"
                "    for (; linha[mostra] != 0; mostra++) { putchar(linha[mostra] < ' ' ? '?' : linha[mostra]); }\n"
                "    printf(\"]\\nLetras: %d, na linha: %d\\nVizinho: %d\\n\", n, mostra, linha[max]);\n"
                "    return 0;\n"
                "}\n"},
};

static void edita_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {8, 2, 'o', 'i'}},
        {6, {8, 4, 'e', 'x', '\b', 'c'}},
        {5, {8, 3, 'o', 'i', '\b'}},
        {5, {8, 3, '\b', '\b', 'a'}},
        {7, {4, 5, 'r', 'a', 't', 'o', 's'}},
        {3, {1, 1, 'a'}},
        {8, {3, 6, 'a', 'b', 'c', '\b', '\b', 'd'}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int keys = case_pick(rng, 1, 20);
    case_add(in, case_pick(rng, 2, 16));
    case_add(in, keys);
    for (int k = 0; k < keys; k++) {
        case_add(in, case_pick(rng, 0, 3) == 0 ? '\b' : case_pick(rng, 'a', 'z'));
    }
}

static void edita_expect(const MissionInput *in, char *out, size_t size)
{
    kshell_edit(in, EDIT_RIGHT, out, size);
}

/* --- separa ------------------------------------------------------------------- */

static const VmFile separa_files[] = {
    {"comandos.h", "#pragma once\n"
                   "int separa(char *linha, char **palavras, int max);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"comandos.h\"\n"
                "int main(void) {\n"
                "    char linha[32];\n"
                "    char *palavras[24];\n"
                "    int max = ler();\n"
                "    int letras = ler();\n"
                "    for (int i = 0; i < letras; i++) { linha[i] = (char)ler(); }\n"
                "    linha[letras] = 0;\n"
                "    int n = separa(linha, palavras, max);\n"
                "    printf(\"Palavras: %d\\n\", n);\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int k = 0;\n"
                "        while (palavras[i][k] != 0) { k++; }\n"
                "        printf(\"%d: [%s]\\n\", k, palavras[i]);\n"
                "    }\n"
                "    return 0;\n"
                "}\n"},
};

static void separa_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {8, 6, 'e', 'c', 'o', ' ', 'o', 'i'}},
        {5, {8, 3, 'e', 'c', 'o'}},
        {8, {8, 6, ' ', ' ', 'a', ' ', ' ', 'b'}},
        {2, {8, 0}},
        {5, {8, 3, ' ', ' ', ' '}},
        {7, {2, 5, 'a', ' ', 'b', ' ', 'c'}},
        {6, {8, 4, 'o', 'i', ' ', ' '}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int letters = case_pick(rng, 1, 20);
    case_add(in, case_pick(rng, 1, 8));
    case_add(in, letters);
    for (int k = 0; k < letters; k++) {
        case_add(in, case_pick(rng, 0, 2) == 0 ? ' ' : case_pick(rng, 'a', 'z'));
    }
}

static void separa_expect(const MissionInput *in, char *out, size_t size)
{
    kshell_split(in, SPLIT_RIGHT, out, size);
}

/* --- executa ------------------------------------------------------------------ */

static const VmFile executa_files[] = {
    {"comandos.h", "#pragma once\n"
                   "#include <stdbool.h>\n"
                   "typedef struct {\n"
                   "    const char *nome;\n"
                   "    void (*roda)(int n, char **palavras);\n"
                   "} Comando;\n"
                   "bool executa(const Comando *tabela, int total,\n"
                   "             int n, char **palavras);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"comandos.h\"\n"
                "static void ecos(int n, char **p) { printf(\"ecos: %d palavras\\n\", n); }\n"
                "static void eco(int n, char **p) { printf(\"eco: %d palavras\\n\", n); }\n"
                "static void limpa(int n, char **p) { printf(\"limpa: %d palavras\\n\", n); }\n"
                "static void ajuda(int n, char **p) { printf(\"ajuda: %d palavras\\n\", n); }\n"
                "int main(void) {\n"
                "    Comando tabela[4] = {{\"ecos\", ecos}, {\"eco\", eco}, {\"limpa\", limpa}, {\"ajuda\", ajuda}};\n"
                "    const char *digitos[7] = {\"ecos\", \"eco\", \"limpa\", \"ajuda\", \"ec\", \"limpas\", \"Eco\"};\n"
                "    char nome[8];\n"
                "    char resto[2] = \"x\";\n"
                "    char *palavras[8];\n"
                "    int total = ler();\n"
                "    const char *texto = digitos[ler()];\n"
                "    int n = ler();\n"
                "    int i = 0;\n"
                "    while (texto[i] != 0) { nome[i] = texto[i]; i++; }\n"
                "    nome[i] = 0;\n"
                "    palavras[0] = nome;\n"
                "    for (int k = 1; k < 8; k++) { palavras[k] = resto; }\n"
                "    int achou = executa(tabela, total, n, palavras);\n"
                "    printf(\"Devolveu: %d\\n\", achou);\n"
                "    return 0;\n"
                "}\n"},
};

static void executa_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {3, {4, 2, 1}}, {3, {4, 1, 2}}, {3, {4, 3, 3}}, {3, {4, 4, 1}}, {3, {4, 5, 1}}, {3, {2, 3, 1}}, {3, {4, 6, 2}}, {3, {0, 1, 1}},
    };
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, SHELL_COMMANDS));
        case_add(in, case_pick(rng, 0, SHELL_WORDS - 1));
        case_add(in, case_pick(rng, 1, 8));
    }
}

static void executa_expect(const MissionInput *in, char *out, size_t size)
{
    kshell_run(in, RUN_RIGHT, out, size);
}

const Mission kshell_missions[KSHELL_MISSIONS] = {
    {
        .id = "edita", .act = 11, .concept = CONCEPT_ARRAYS,
        .title = {"Uma linha que se corrige", "A line you can correct"},
        .brief = {"Peça 15. A linha tem n letras e um 0 no fim. Se c é APAGA, tire a última letra, se houver uma. Senão, junte c, "
                  "se ainda couber com o 0 em max lugares. Deixe o 0 no fim e devolva quantas letras ficaram.",
                  "Part 15. The line has n letters and a 0 at the end. If c is APAGA, take off the last letter, if there is one. "
                  "Otherwise add c, if it still fits, with the 0, in max places. Leave the 0 at the end and return how many "
                  "letters there are."},
        .hint = {"Apagar é só n--: a letra fica lá, mas linha[n] = 0 a esconde. Uma letra nova cabe quando n + 1 < max.",
                 "Erasing is just n--: the letter stays there, but linha[n] = 0 hides it. A new letter fits when n + 1 < max."},
        .starter = "#include \"comandos.h\"\n"
                   "\n"
                   "int edita(char *linha, int n, int max, char c) {\n"
                   "    // E se c for APAGA?\n"
                   "    if (n + 1 < max) {\n"
                   "        linha[n++] = c;\n"
                   "    }\n"
                   "    linha[n] = 0;\n"
                   "    return n;\n"
                   "}\n",
        .starter_en = "#include \"comandos.h\"\n"
                      "\n"
                      "int edita(char *line, int n, int max, char c) {\n"
                      "    // What if c is APAGA?\n"
                      "    if (n + 1 < max) {\n"
                      "        line[n++] = c;\n"
                      "    }\n"
                      "    line[n] = 0;\n"
                      "    return n;\n"
                      "}\n",
        FILES(edita_files),
        .make = edita_make, .expect = edita_expect, .need = NEED_FREESTANDING, .par = 260,
    },
    {
        .id = "separa", .act = 11, .concept = CONCEPT_POINTERS,
        .title = {"Da linha às palavras", "From line to words"},
        .brief = {"Peça 16. Ponha em palavras o endereço de cada palavra da linha, até max, e troque por 0 o espaço que vem depois "
                  "dela. Pode haver espaços a mais, no começo, no meio e no fim. Devolva quantas palavras achou.",
                  "Part 16. Put in palavras the address of each word of the line, up to max, and turn the space after it into a "
                  "0. There may be extra spaces, at the start, in the middle and at the end. Return how many words you found."},
        .hint = {"Num laço: pule os espaços, pare se chegou ao 0, guarde linha em palavras[n++], ande até o próximo espaço e "
                 "ponha 0 nele.",
                 "In a loop: skip the spaces, stop if you got to the 0, keep linha in palavras[n++], walk to the next space "
                 "and put a 0 there."},
        .starter = "#include \"comandos.h\"\n"
                   "\n"
                   "int separa(char *linha, char **palavras, int max) {\n"
                   "    // A linha inteira ainda é uma palavra só.\n"
                   "    palavras[0] = linha;\n"
                   "    return 1;\n"
                   "}\n",
        .starter_en = "#include \"comandos.h\"\n"
                      "\n"
                      "int separa(char *line, char **words, int max) {\n"
                      "    // The whole line is still a single word.\n"
                      "    words[0] = line;\n"
                      "    return 1;\n"
                      "}\n",
        FILES(separa_files),
        .make = separa_make, .expect = separa_expect, .need = NEED_FREESTANDING, .par = 260,
    },
    {
        .id = "executa", .act = 11, .concept = CONCEPT_CALLBACKS,
        .title = {"O nome vira função", "From name to function"},
        .brief = {"Peça 17. Procure em tabela, que tem total comandos, o que se chama palavras[0]. Se achar, chame a função roda "
                  "dele com n e palavras, e devolva true. Se não, devolva false. Não há strcmp no kernel.",
                  "Part 17. Look in tabela, which has total commands, for the one named palavras[0]. If you find it, call its "
                  "roda function with n and palavras, and return true. If not, return false. There is no strcmp in the kernel."},
        .hint = {"Escreva uma static bool iguais(a, b): ande enquanto as letras são as mesmas e não são 0. No fim, os dois "
                 "precisam estar no 0.",
                 "Write a static bool same(a, b): walk while the letters are the same and are not 0. At the end, both must be "
                 "at the 0."},
        .starter = "#include \"comandos.h\"\n"
                   "\n"
                   "bool executa(const Comando *tabela, int total,\n"
                   "             int n, char **palavras) {\n"
                   "    for (int i = 0; i < total; i++) {\n"
                   "        // Mesmo endereço ou mesmas letras?\n"
                   "        if (tabela[i].nome == palavras[0]) {\n"
                   "            tabela[i].roda(n, palavras);\n"
                   "            return true;\n"
                   "        }\n"
                   "    }\n"
                   "    return false;\n"
                   "}\n",
        .starter_en = "#include \"comandos.h\"\n"
                      "\n"
                      "bool executa(const Comando *table, int total,\n"
                      "             int n, char **words) {\n"
                      "    for (int i = 0; i < total; i++) {\n"
                      "        // Same address or same letters?\n"
                      "        if (table[i].nome == words[0]) {\n"
                      "            table[i].roda(n, words);\n"
                      "            return true;\n"
                      "        }\n"
                      "    }\n"
                      "    return false;\n"
                      "}\n",
        FILES(executa_files),
        .make = executa_make, .expect = executa_expect, .need = NEED_FREESTANDING, .par = 260,
    },
};
