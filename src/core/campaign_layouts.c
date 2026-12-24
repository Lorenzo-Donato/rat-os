/* Act 7: one place in memory seen in more than one way: a union, the
 * bytes of a float and a struct that ends in an array. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* --- carga ------------------------------------------------------------------- */

static const VmFile carga_files[] = {
    {"carga.h", "enum Tipo { QUEIJO, AGUA, CAIXA };\n"
                "struct Lados { int largura; int altura; };\n"
                "union Dentro {\n"
                "    int pecas;           // QUEIJO\n"
                "    double litros;       // AGUA\n"
                "    struct Lados lados;  // CAIXA\n"
                "};\n"
                "struct Carga {\n"
                "    enum Tipo tipo;      // a etiqueta: o que há em u\n"
                "    union Dentro u;\n"
                "};\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"carga.h\"\n"
                "int peso(struct Carga *c);\n"
                "int main(void) {\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        struct Carga c;\n"
                "        c.tipo = ler();\n"
                "        int a = ler();\n"
                "        int b = ler();\n"
                "        if (c.tipo == QUEIJO) { c.u.pecas = a; }\n"
                "        else if (c.tipo == AGUA) { c.u.litros = a / 2.0; }\n"
                "        else { c.u.lados.largura = a; c.u.lados.altura = b; }\n"
                "        printf(\"%d \", peso(&c));\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void carga_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {2, 0, 3, 0, 1, 3, 0}}, /* 3 pieces, 1.5 liters */
        {4, {1, 2, 4, 5}},
        {4, {1, 1, 1, 0}},          /* half a liter */
        {4, {1, 0, 0, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 2, 7);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        const int kind = (int)case_pick(rng, 0, 2);
        case_add(in, kind);
        case_add(in, case_pick(rng, 1, 9));
        case_add(in, kind == 2 ? case_pick(rng, 1, 9) : 0);
    }
}

static void carga_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t grams[MISSION_INPUTS];
    for (int k = 0; k < in->v[0]; k++) {
        const int32_t *c = &in->v[1 + 3 * k];
        grams[k] = c[0] == 0 ? c[1] * 200 : c[0] == 1 ? c[1] * 500 : c[1] * c[2] * 10;
    }
    case_print(grams, (int)in->v[0], out, size);
}

/* --- termometro -------------------------------------------------------------- */

static const VmFile termometro_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "float le(unsigned bits);\n"
                "int main(void) {\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { printf(\"%.1f \", le(ler())); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

/* What the sensor sends for so many half degrees. */
static int32_t raw_of(int halves)
{
    const float f = (float)halves / 2.0f;
    int32_t raw;
    memcpy(&raw, &f, sizeof raw);
    return raw;
}

static void termometro_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed halves[] = {{1, {50}}, {2, {-7, 0}}, {3, {1, 2, 3}}};
    MissionInput list = {.count = 0};
    if (!FIXED(halves, i, &list)) {
        case_list(&list, rng, case_pick(rng, 1, 5), -80, 200);
        list.v[0] = 0;
    }
    case_add(in, list.count);
    for (int k = 0; k < list.count; k++) {
        case_add(in, raw_of((int)list.v[k]));
    }
}

static void termometro_expect(const MissionInput *in, char *out, size_t size)
{
    size_t used = 0;
    for (int i = 1; i < in->count; i++) {
        float f;
        memcpy(&f, &in->v[i], sizeof f);
        used += (size_t)snprintf(out + used, size - used, "%.1f ", (double)f);
    }
    snprintf(out + used, size - used, "\n");
}

/* --- carta ------------------------------------------------------------------- */

static const VmFile carta_files[] = {
    {"carta.h", "struct Carta {\n"
                "    int tamanho;\n"
                "    char texto[];\n"
                "};\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"carta.h\"\n"
                "struct Carta *escreve(char *s);\n"
                "int main(void) {\n"
                "    char s[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { s[i] = (char)ler(); }\n"
                "    struct Carta *c = escreve(s);\n"
                "    for (int i = 0; i < n; i++) { s[i] = '?'; }\n"
                "    printf(\"[%s]\\n \", c->texto);\n"
                "    // Um traço para cada letra que ela diz ter.\n"
                "    for (int i = 0; i < c->tamanho; i++) { putchar('-'); }\n"
                "    putchar('\\n');\n"
                "    free(c);\n"
                "    return 0;\n"
                "}\n"},
};

static void carta_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {3, 'r', 'a', 't'}},
        {1, {0}}, /* an empty letter still has its 0 */
        {2, {1, 'k'}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 4, 20);
    case_list(in, rng, n, 'a', 'z');
}

static void carta_expect(const MissionInput *in, char *out, size_t size)
{
    char text[MISSION_INPUTS] = {0};
    for (int i = 1; i < in->count; i++) {
        text[i - 1] = (char)in->v[i];
    }
    snprintf(out, size, "[%s]\n %.*s\n", text, (int)in->v[0], "--------------------");
}

/* --- the list ---------------------------------------------------------------- */

const Mission layout_missions[LAYOUT_MISSIONS] = {
    {
        .id = "carga", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Carga de vários tipos", "Cargo of many kinds"},
        .brief = {"Uma carga é queijo (peças de 200 g), água (litros, 1000 g cada) ou caixa (largura vezes altura vezes "
                  "10 g). Só uma por vez, então elas dividem a memória numa union. Escreva int peso(struct Carga *c), em "
                  "gramas.",
                  "A cargo is cheese (pieces of 200 g), water (liters, 1000 g each) or a box (width times height times "
                  "10 g). Only one at a time, so they share the memory in a union. Write int peso(struct Carga *c), in "
                  "grams."},
        .hint = {"Olhe a etiqueta antes de abrir: if (c->tipo == AGUA) { return (int)(c->u.litros * 1000); } e assim com "
                 "as outras duas.",
                 "Look at the label before opening: if (c->tipo == AGUA) { return (int)(c->u.litros * 1000); } and so on "
                 "for the other two."},
        .starter = "#include \"carga.h\"\n"
                   "\n"
                   "int peso(struct Carga *c) {\n"
                   "    // Toda carga é queijo?\n"
                   "    return c->u.pecas * 200;\n"
                   "}\n",
        .starter_en = "#include \"carga.h\"\n"
                      "\n"
                      "int peso(struct Carga *c) {\n"
                      "    // Is every cargo cheese?\n"
                      "    return c->u.pecas * 200;\n"
                      "}\n",
        .function = "peso", FILES(carga_files),
        .make = carga_make, .expect = carga_expect, .par = 100,
    },
    {
        .id = "termometro", .act = 7, .concept = CONCEPT_POINTERS,
        .title = {"O termômetro em pedaços", "Thermometer in pieces"},
        .brief = {"O sensor manda os 4 bytes de um float dentro de um unsigned. Escreva float le(unsigned bits), que "
                  "devolve a temperatura. O ponteiro convertido parece funcionar, mas o C o proíbe: leia sem ele.",
                  "The sensor sends the 4 bytes of a float inside an unsigned. Write float le(unsigned bits), which "
                  "returns the temperature. The converted pointer seems to work, but C forbids it: read without it."},
        .hint = {"float f; memcpy(&f, &bits, sizeof f); return f; Os bytes passam de um para o outro, e cada variável só "
                 "é lida com o seu tipo.",
                 "float f; memcpy(&f, &bits, sizeof f); return f; The bytes go from one to the other, and each variable "
                 "is only read with its own type."},
        .starter = "#include <string.h>\n"
                   "\n"
                   "float le(unsigned bits) {\n"
                   "    // Um unsigned visto como float:\n"
                   "    // em C, isto é indefinido.\n"
                   "    return *(float *)&bits;\n"
                   "}\n",
        .starter_en = "#include <string.h>\n"
                      "\n"
                      "float le(unsigned bits) {\n"
                      "    // An unsigned seen as a float:\n"
                      "    // in C, this is undefined.\n"
                      "    return *(float *)&bits;\n"
                      "}\n",
        .function = "le", FILES(termometro_files),
        .make = termometro_make, .expect = termometro_expect, .need = NEED_NO_PUN, .par = 58,
    },
    {
        .id = "carta", .act = 7, .concept = CONCEPT_HEAP,
        .title = {"Uma carta num bloco só", "One letter, one block"},
        .brief = {"struct Carta termina em char texto[]: um vetor sem tamanho, que usa o que sobrar do bloco. Escreva "
                  "struct Carta *escreve(char *s): um malloc só, com o tamanho e uma cópia do texto. Quem chama dá um "
                  "free só.",
                  "struct Carta ends in char texto[]: an array with no size, which uses what is left of the block. Write "
                  "struct Carta *escreve(char *s): a single malloc, with the length and a copy of the text. The caller "
                  "frees it once."},
        .hint = {"sizeof(struct Carta) não conta o texto. Peça os dois juntos: malloc(sizeof(struct Carta) + n + 1), com "
                 "1 a mais para o 0 do fim.",
                 "sizeof(struct Carta) does not count the text. Ask for both together: malloc(sizeof(struct Carta) + n + "
                 "1), with 1 more for the 0 at the end."},
        .starter = "#include <stdlib.h>\n"
                   "#include <string.h>\n"
                   "#include \"carta.h\"\n"
                   "\n"
                   "struct Carta *escreve(char *s) {\n"
                   "    int n = strlen(s);\n"
                   "    // Onde vai ficar o texto?\n"
                   "    struct Carta *c = malloc(sizeof(struct Carta));\n"
                   "    c->tamanho = n;\n"
                   "    strcpy(c->texto, s);\n"
                   "    return c;\n"
                   "}\n",
        .starter_en = "#include <stdlib.h>\n"
                      "#include <string.h>\n"
                      "#include \"carta.h\"\n"
                      "\n"
                      "struct Carta *escreve(char *s) {\n"
                      "    int n = strlen(s);\n"
                      "    // Where is the text going to live?\n"
                      "    struct Carta *c = malloc(sizeof(struct Carta));\n"
                      "    c->tamanho = n;\n"
                      "    strcpy(c->texto, s);\n"
                      "    return c;\n"
                      "}\n",
        .function = "escreve", FILES(carta_files),
        .make = carta_make, .expect = carta_expect, .par = 180,
    },
};
