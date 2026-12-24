/* What C lets a program say: macros, void *, enums with typedef and
 * functions with "...". */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* --- quadrado ---------------------------------------------------------------- */

static void quadrado_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {2, 3}}, {2, {1, 1}}, {2, {0, 2}}, {2, {4, 5}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 20));
        case_add(in, case_pick(rng, 1, 12));
    }
}

static void quadrado_expect(const MissionInput *in, char *out, size_t size)
{
    const int side = (int)(in->v[0] + in->v[1]);
    const int b = (int)in->v[1];
    snprintf(out, size, "Area: %d\nPartes: %d\n", side * side, 400 / (b * b));
}

/* --- generica ---------------------------------------------------------------- */

static const VmFile generica_files[] = {
    {"teste.c", "#include <stddef.h>\n"
                "#include <stdio.h>\n"
                "void troca_tudo(void *a, void *b, size_t n);\n"
                "int main(void) {\n"
                "    int a = ler();\n"
                "    int b = ler();\n"
                "    double c = ler() / 2.0;\n"
                "    double d = ler() / 2.0;\n"
                "    troca_tudo(&a, &b, sizeof(int));\n"
                "    troca_tudo(&c, &d, sizeof(double));\n"
                "    printf(\"%d %d\\n%.1f %.1f\\n\", a, b, c, d);\n"
                "    return 0;\n"
                "}\n"},
};

static void generica_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 5, 3, 5}}, {4, {0, -1, 0, -7}}, {4, {8, 8, 1, 2}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    for (int k = 0; k < 4; k++) {
        case_add(in, case_pick(rng, -99, 99));
    }
}

static void generica_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d %d\n%.1f %.1f\n", (int)in->v[1], (int)in->v[0], in->v[3] / 2.0, in->v[2] / 2.0);
}

/* --- humor ------------------------------------------------------------------- */

static const VmFile humor_files[] = {
    {"humor.h", "typedef enum { CALMO, ALERTA, FUGINDO } Humor;\n"},
    {"teste.c", "#include <stdio.h>\n"
                "#include \"humor.h\"\n"
                "Humor proximo(Humor h, int perigo);\n"
                "int main(void) {\n"
                "    char *nome[] = {\"calmo\", \"alerta\", \"fugindo\"};\n"
                "    Humor h = CALMO;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        h = proximo(h, ler());\n"
                "        printf(\"%s \", nome[h]);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void humor_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 1, 1, 0, 0, 0}},
        {2, {1, 0}},
        {5, {4, 1, 1, 1, 0}},
        {5, {4, 1, 0, 1, 0}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 5, 14), 0, 1);
    }
}

static void humor_expect(const MissionInput *in, char *out, size_t size)
{
    static const char *const names[] = {"calmo ", "alerta ", "fugindo "};
    int mood = 0;
    out[0] = 0;
    for (int i = 1; i < in->count; i++) {
        mood += in->v[i] != 0 ? mood < 2 : -(mood > 0);
        strncat(out, names[mood], size - strlen(out) - 1);
    }
}

/* --- diario ------------------------------------------------------------------ */

static const VmFile diario_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void diario(const char *tipos, ...);\n"
                "int main(void) {\n"
                "    int a = ler();\n"
                "    int b = ler();\n"
                "    diario(\"sd\", \"queijo\", a);\n"
                "    diario(\"sfsd\", \"agua\", b / 2.0, \"sala\", a);\n"
                "    diario(\"ddd\", a, b, a + b);\n"
                "    diario(\"s\", \"fim\");\n"
                "    return 0;\n"
                "}\n"},
};

static void diario_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {4, 3}}, {2, {0, 0}}, {2, {-2, 1}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -50, 50));
        case_add(in, case_pick(rng, 0, 99));
    }
}

static void diario_expect(const MissionInput *in, char *out, size_t size)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    snprintf(out, size, "queijo %d\nagua %.1f sala %d\n%d %d %d\nfim\n", a, b / 2.0, a, a, b, a + b);
}

/* --- the list ---------------------------------------------------------------- */

const Mission fluent_missions[FLUENT_MISSIONS] = {
    {
        .id = "quadrado", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"A macro que erra a conta", "The macro that misfires"},
        .brief = {"O programa mostra o quadrado de a + b e 400 dividido pelo quadrado de b. A main está certa: quem erra "
                  "é a macro. Conserte só a linha do #define.",
                  "The program prints the square of a + b, and 400 divided by the square of b. main is right: the macro "
                  "is what goes wrong. Fix only the #define line."},
        .hint = {"O preprocessador troca texto: QUADRADO(a + b) vira a + b * a + b. Ponha parênteses em volta de cada x "
                 "e mais um par em volta de tudo.",
                 "The preprocessor swaps text: SQUARE(a + b) becomes a + b * a + b. Put parentheses around each x and "
                 "one more pair around it all."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "#define QUADRADO(x) x * x\n"
                   "\n"
                   "int main(void) {\n"
                   "    int a = ler();\n"
                   "    int b = ler();\n"
                   "\n"
                   "    printf(\"Area: %d\\n\", QUADRADO(a + b));\n"
                   "    printf(\"Partes: %d\\n\", 400 / QUADRADO(b));\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "#define SQUARE(x) x * x\n"
                      "\n"
                      "int main(void) {\n"
                      "    int a = ler();\n"
                      "    int b = ler();\n"
                      "\n"
                      "    printf(\"Area: %d\\n\", SQUARE(a + b));\n"
                      "    printf(\"Partes: %d\\n\", 400 / SQUARE(b));\n"
                      "    return 0;\n"
                      "}\n",
        .make = quadrado_make, .expect = quadrado_expect, .par = 12,
    },
    {
        .id = "generica", .act = 6, .concept = CONCEPT_POINTERS,
        .title = {"Troca para qualquer tipo", "A swap for any type"},
        .brief = {"Escreva void troca_tudo(void *a, void *b, size_t n): troca os n bytes que estão em a com os n que "
                  "estão em b. Tem de servir para int, para double e para o que vier.",
                  "Write void troca_tudo(void *a, void *b, size_t n): it swaps the n bytes at a with the n at b. It must "
                  "work for int, for double and for whatever comes."},
        .hint = {"Não se lê *a quando a é void *. Use unsigned char *x = a; unsigned char *y = b; e troque x[i] com "
                 "y[i], para i de 0 a n - 1.",
                 "You cannot read *a when a is a void *. Use unsigned char *x = a; unsigned char *y = b; and swap x[i] "
                 "with y[i], for i from 0 to n - 1."},
        .starter = "#include <stddef.h>\n"
                   "\n"
                   "void troca_tudo(void *a, void *b, size_t n) {\n"
                   "    // E quando n não é sizeof(int)?\n"
                   "    int *x = a;\n"
                   "    int *y = b;\n"
                   "    int t = *x;\n"
                   "    *x = *y;\n"
                   "    *y = t;\n"
                   "}\n",
        .starter_en = "#include <stddef.h>\n"
                      "\n"
                      "void troca_tudo(void *a, void *b, size_t n) {\n"
                      "    // What if n is not sizeof(int)?\n"
                      "    int *x = a;\n"
                      "    int *y = b;\n"
                      "    int t = *x;\n"
                      "    *x = *y;\n"
                      "    *y = t;\n"
                      "}\n",
        .function = "troca_tudo", FILES(generica_files),
        .make = generica_make, .expect = generica_expect, .par = 95,
    },
    {
        .id = "humor", .act = 8, .concept = CONCEPT_CONDITIONS,
        .title = {"O humor do rato", "The rat's mood"},
        .brief = {"O rato está CALMO, ALERTA ou FUGINDO. Com perigo, o humor sobe um degrau; sem perigo, desce um. No "
                  "topo e no chão, fica onde está. Escreva Humor proximo(Humor h, int perigo).",
                  "The rat is CALMO (calm), ALERTA (alert) or FUGINDO (running away). With danger its mood goes one step "
                  "up; without it, one step down. At the top and at the bottom it stays. Write Humor proximo(Humor h, "
                  "int perigo)."},
        .hint = {"Um switch (h) com um case para cada humor, e em cada um duas respostas: return perigo ? FUGINDO : "
                 "CALMO; é a de ALERTA.",
                 "A switch (h) with a case for each mood, and in each one two answers: return perigo ? FUGINDO : CALMO; "
                 "is the one for ALERTA."},
        .starter = "#include \"humor.h\"\n"
                   "\n"
                   "Humor proximo(Humor h, int perigo) {\n"
                   "    switch (h) {\n"
                   "    case CALMO:\n"
                   "        return perigo ? ALERTA : CALMO;\n"
                   "    case ALERTA:\n"
                   "        return perigo ? FUGINDO : CALMO;\n"
                   "    default:\n"
                   "        // Quem fugia se acalma de uma vez?\n"
                   "        return perigo ? FUGINDO : CALMO;\n"
                   "    }\n"
                   "}\n",
        .starter_en = "#include \"humor.h\"\n"
                      "\n"
                      "Humor proximo(Humor h, int perigo) {\n"
                      "    switch (h) {\n"
                      "    case CALMO:\n"
                      "        return perigo ? ALERTA : CALMO;\n"
                      "    case ALERTA:\n"
                      "        return perigo ? FUGINDO : CALMO;\n"
                      "    default:\n"
                      "        // Does a fleeing rat calm down at once?\n"
                      "        return perigo ? FUGINDO : CALMO;\n"
                      "    }\n"
                      "}\n",
        .function = "proximo", FILES(humor_files),
        .make = humor_make, .expect = humor_expect, .par = 112,
    },
    {
        .id = "diario", .act = 8, .concept = CONCEPT_FUNCTIONS,
        .title = {"O diário de bordo", "The logbook"},
        .brief = {"Escreva void diario(const char *tipos, ...): cada letra de tipos diz o que vem nas reticências. d é "
                  "int, s é texto e f é double (com %.1f). Mostre cada um com um espaço, e \\n no fim da linha.",
                  "Write void diario(const char *tipos, ...): each letter of tipos says what comes in the ellipsis. d is "
                  "an int, s a text and f a double (with %.1f). Print each with a space, and \\n at the end of the line."},
        .hint = {"Falta o caso do f: printf(\"%.1f \", va_arg(ap, double)); Cada va_arg consome um argumento, então "
                 "nenhum pode ser pulado.",
                 "The case for f is missing: printf(\"%.1f \", va_arg(ap, double)); Each va_arg uses up one argument, so "
                 "none can be skipped."},
        .starter = "#include <stdarg.h>\n"
                   "#include <stdio.h>\n"
                   "\n"
                   "void diario(const char *tipos, ...) {\n"
                   "    va_list ap;\n"
                   "    va_start(ap, tipos);\n"
                   "    for (int i = 0; tipos[i] != 0; i++) {\n"
                   "        if (tipos[i] == 'd') {\n"
                   "            printf(\"%d \", va_arg(ap, int));\n"
                   "        } else if (tipos[i] == 's') {\n"
                   "            printf(\"%s \", va_arg(ap, char *));\n"
                   "        }\n"
                   "        // E quando a letra é f?\n"
                   "    }\n"
                   "    va_end(ap);\n"
                   "    printf(\"\\n\");\n"
                   "}\n",
        .starter_en = "#include <stdarg.h>\n"
                      "#include <stdio.h>\n"
                      "\n"
                      "void diario(const char *tipos, ...) {\n"
                      "    va_list ap;\n"
                      "    va_start(ap, tipos);\n"
                      "    for (int i = 0; tipos[i] != 0; i++) {\n"
                      "        if (tipos[i] == 'd') {\n"
                      "            printf(\"%d \", va_arg(ap, int));\n"
                      "        } else if (tipos[i] == 's') {\n"
                      "            printf(\"%s \", va_arg(ap, char *));\n"
                      "        }\n"
                      "        // What if the letter is f?\n"
                      "    }\n"
                      "    va_end(ap);\n"
                      "    printf(\"\\n\");\n"
                      "}\n",
        .function = "diario", FILES(diario_files),
        .make = diario_make, .expect = diario_expect, .par = 125,
    },
};
