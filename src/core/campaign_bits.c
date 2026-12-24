/* Bits, one new gesture at a time: building a number, asking with a mask,
 * flags, fields, small values packed together and a bitset. */
#include <stdio.h>

#include "core/campaign_parts.h"

/* --- terminal ---------------------------------------------------------------- */

static void terminal_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 1, 0, 1, 1}},
        {2, {1, 1}},
        {4, {3, 0, 0, 1}}, /* zeros in front weigh nothing */
        {4, {3, 1, 0, 0}}, /* zeros behind do */
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 4, 16), 0, 1);
    }
}

static void terminal_expect(const MissionInput *in, char *out, size_t size)
{
    int code = 0;
    for (int i = 1; i < in->count; i++) {
        code = (code << 1) | (int)in->v[i];
    }
    snprintf(out, size, "Codigo: %d\n", code);
}

/* --- portas ------------------------------------------------------------------ */

static const VmFile portas_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int abre(int cracha, int porta);\n"
                "int main(void) {\n"
                "    int cracha = ler();\n"
                "    int porta = ler();\n"
                "    printf(\"%s\\n\", abre(cracha, porta) ? \"aberta\" : \"fechada\");\n"
                "    return 0;\n"
                "}\n"},
};

static void portas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {2, {7, 5}},
        {2, {4, 5}},  /* one of the two is not enough */
        {2, {5, 5}},
        {2, {6, 0}},  /* a door that asks for nothing */
        {2, {1, 2}},
        {2, {0, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int badge = (int)case_pick(rng, 0, 31);
    case_add(in, badge);
    /* half of the doors ask only for what the badge has */
    case_add(in, case_pick(rng, 0, 31) & (case_pick(rng, 0, 1) ? badge : 31));
}

static void portas_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s\n", (in->v[0] & in->v[1]) == in->v[1] ? "aberta" : "fechada");
}

/* --- habilidades ------------------------------------------------------------- */

static void habilidades_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 1, 0, 1, 2, 4, 2}},
        {5, {2, 2, 0, 4, 0}},       /* taking away what it never had */
        {7, {3, 1, 1, 2, 1, 4, 1}},
        {7, {3, 1, 3, 3, 3, 3, 3}}, /* flipped twice */
        {3, {1, 4, 2}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 3, 11);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 1, 4));
        case_add(in, case_pick(rng, 0, 3));
    }
}

static void habilidades_expect(const MissionInput *in, char *out, size_t size)
{
    int rat = 0;
    size_t used = 0;
    out[0] = 0;
    for (int k = 1; k + 1 < in->count; k += 2) {
        const int f = 1 << in->v[k + 1];
        switch (in->v[k]) {
        case 1: rat |= f; break;
        case 2: rat &= ~f; break;
        case 3: rat ^= f; break;
        default: used += (size_t)snprintf(out + used, size - used, "%d ", (rat & f) != 0); break;
        }
    }
    snprintf(out + used, size - used, "\nFlags: %d\n", rat);
}

/* --- frequencia -------------------------------------------------------------- */

static void frequencia_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {2, {1, 3381}},      /* 5 3 26 */
        {2, {1, 19765}},     /* the same, with noise above it */
        {3, {2, 15, 112}},   /* only the source, only the channel */
        {2, {1, 65535}},
        {2, {1, 0}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 6), 0, 65535);
    }
}

static void frequencia_expect(const MissionInput *in, char *out, size_t size)
{
    size_t used = 0;
    for (int i = 1; i < in->count; i++) {
        const int s = (int)in->v[i];
        used += (size_t)snprintf(out + used, size - used, "%d %d %d\n", s & 15, (s >> 4) & 7, (s >> 7) & 127);
    }
}

/* --- colonia ----------------------------------------------------------------- */

static const VmFile colonia_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void muda(unsigned *mapa, int rato, unsigned estado);\n"
                "int main(void) {\n"
                "    unsigned mapa = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int rato = ler();\n"
                "        unsigned estado = ler();\n"
                "        muda(&mapa, rato, estado);\n"
                "    }\n"
                "    // Os 16 ratos, do 0 ao 15, em 4 bytes.\n"
                "    for (int r = 0; r < 16; r++) { printf(\"%u \", mapa >> 2 * r & 3u); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void colonia_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {2, 1, 1, 1, 2}},        /* 1, then 2: not 3 */
        {3, {1, 0, 3}},
        {5, {2, 2, 3, 2, 0}},        /* back to sleep */
        {7, {3, 4, 3, 5, 3, 4, 1}},  /* the neighbor stays */
        {3, {1, 15, 2}},             /* the last one, up to bit 31 */
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 4, 11);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 15) % (k % 2 == 0 ? 16 : 4));
        case_add(in, case_pick(rng, 0, 3));
    }
}

static void colonia_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t state[16] = {0};
    for (int k = 1; k + 1 < in->count; k += 2) {
        state[in->v[k]] = in->v[k + 1];
    }
    case_print(state, 16, out, size);
}

/* --- visitadas --------------------------------------------------------------- */

static const VmFile visitadas_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int visita(unsigned *bits, int casa);\n"
                "int main(void) {\n"
                "    unsigned bits[2] = {0, 0};\n"
                "    int n = ler();\n"
                "    int novas = 0;\n"
                "    for (int i = 0; i < n; i++) { novas += visita(bits, ler()); }\n"
                "    printf(\"Novas: %d\\n\", novas);\n"
                "    // 64 casas em 8 bytes; num int visto[64], seriam 256.\n"
                "    return 0;\n"
                "}\n"},
};

static void visitadas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {3, 5, 9, 5}},
        {4, {3, 3, 35, 3}},   /* the same bit, in another unsigned */
        {2, {1, 0}},
        {5, {4, 31, 63, 31, 63}},
        {4, {3, 7, 7, 7}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    const int n = (int)case_pick(rng, 6, 22);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 11) + 32 * case_pick(rng, 0, 1));
    }
}

static void visitadas_expect(const MissionInput *in, char *out, size_t size)
{
    bool seen[64] = {false};
    int fresh = 0;
    for (int k = 1; k < in->count; k++) {
        fresh += !seen[in->v[k]];
        seen[in->v[k]] = true;
    }
    snprintf(out, size, "Novas: %d\n", fresh);
}

/* --- the list ---------------------------------------------------------------- */

const Mission bits_missions[BITS_MISSIONS] = {
    {
        .id = "terminal", .act = 2, .concept = CONCEPT_BITS,
        .title = {"O terminal danificado", "The broken terminal"},
        .brief = {"O terminal só manda 0 e 1. Leia n e n bits, do mais alto ao mais baixo, e remonte o número: 1 0 1 1 é "
                  "11. Mostre \"Codigo: 11\". Use << e |.",
                  "The terminal only sends 0s and 1s. Read n and n bits, from the highest to the lowest, and rebuild the "
                  "number: 1 0 1 1 is 11. Print \"Codigo: 11\". Use << and |."},
        .hint = {"codigo << 1 empurra todos os bits uma casa para a esquerda e deixa um 0 no fim. Nesse lugar vazio "
                 "entra o bit novo: codigo = (codigo << 1) | bit;",
                 "code << 1 pushes every bit one place to the left and leaves a 0 at the end. The new bit goes into that "
                 "empty place: code = (code << 1) | bit;"},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "    int codigo = 0;\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        int bit = ler();\n"
                   "        // Todos os bits caem na mesma casa.\n"
                   "        codigo = codigo | bit;\n"
                   "    }\n"
                   "\n"
                   "    printf(\"Codigo: %d\\n\", codigo);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "    int code = 0;\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        int bit = ler();\n"
                      "        // Every bit lands on the same place.\n"
                      "        code = code | bit;\n"
                      "    }\n"
                      "\n"
                      "    printf(\"Codigo: %d\\n\", code);\n"
                      "    return 0;\n"
                      "}\n",
        .make = terminal_make, .expect = terminal_expect, .need = NEED_BITS, .par = 50,
    },
    {
        .id = "portas", .act = 3, .concept = CONCEPT_BITS,
        .title = {"As portas do subsolo", "The basement doors"},
        .brief = {"Cada bit do crachá é uma permissão; cada bit da porta, uma exigência. Escreva int abre(int cracha, "
                  "int porta): 1 se o crachá tem todos os bits que a porta pede, 0 se falta algum.",
                  "Each bit of the badge is a permission; each bit of the door, a demand. Write int abre(int cracha, int "
                  "porta): 1 if the badge has every bit the door asks for, 0 if any is missing."},
        .hint = {"cracha & porta fica só com os bits que os dois têm. Se isso for igual a porta, não faltou nenhum. "
                 "Cuidado: == vem antes de &, então use parênteses.",
                 "cracha & porta keeps only the bits both have. If that equals porta, none is missing. Careful: == goes "
                 "before &, so use parentheses."},
        .starter = "// Permissões: 1 cozinha, 2 oficina,\n"
                   "// 4 servidores, 8 cofre.\n"
                   "int abre(int cracha, int porta) {\n"
                   "    // Basta ter uma das permissões?\n"
                   "    return (cracha & porta) != 0;\n"
                   "}\n",
        .starter_en = "// Permissions: 1 kitchen, 2 workshop,\n"
                      "// 4 servers, 8 safe.\n"
                      "int abre(int cracha, int porta) {\n"
                      "    // Is one of the permissions enough?\n"
                      "    return (cracha & porta) != 0;\n"
                      "}\n",
        .function = "abre", FILES(portas_files),
        .make = portas_make, .expect = portas_expect, .need = NEED_BITS, .par = 12,
    },
    {
        .id = "habilidades", .act = 4, .concept = CONCEPT_BITS,
        .title = {"O rato multifuncional", "The rat of all trades"},
        .brief = {"Cada ofício do rato é um bit. Leia n ordens, cada uma com o ofício (0 a 3): 1 ensina, 2 tira, 3 "
                  "inverte, 4 pergunta (mostre 1 ou 0 e um espaço). No fim, \"Flags: 5\" noutra linha.",
                  "Each of the rat's trades is a bit. Read n orders, each with a trade (0 to 3): 1 teaches it, 2 takes "
                  "it away, 3 flips it, 4 asks (print 1 or 0 and a space). At the end, \"Flags: 5\" on another line."},
        .hint = {"|= acende, ^= inverte e & pergunta. Para apagar sem depender de como estava, use a máscara ao "
                 "contrário: rato &= ~f;",
                 "|= lights, ^= flips and & asks. To put a bit out no matter how it was, use the mask turned around: rat "
                 "&= ~f;"},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "#define MINERADOR  (1 << 0)\n"
                   "#define SOLDADO    (1 << 1)\n"
                   "#define BATEDOR    (1 << 2)\n"
                   "#define CONSTRUTOR (1 << 3)\n"
                   "\n"
                   "int main(void) {\n"
                   "    int oficios[4] = {MINERADOR, SOLDADO,\n"
                   "                      BATEDOR, CONSTRUTOR};\n"
                   "    int rato = 0;\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        int ordem = ler();\n"
                   "        int f = oficios[ler()];\n"
                   "        if (ordem == 1) {\n"
                   "            rato |= f;\n"
                   "        } else if (ordem == 2) {\n"
                   "            // E se ele já não tinha o ofício?\n"
                   "            rato ^= f;\n"
                   "        } else if (ordem == 3) {\n"
                   "            rato ^= f;\n"
                   "        } else {\n"
                   "            printf(\"%d \", (rato & f) != 0);\n"
                   "        }\n"
                   "    }\n"
                   "\n"
                   "    printf(\"\\nFlags: %d\\n\", rato);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "#define MINER   (1 << 0)\n"
                      "#define SOLDIER (1 << 1)\n"
                      "#define SCOUT   (1 << 2)\n"
                      "#define BUILDER (1 << 3)\n"
                      "\n"
                      "int main(void) {\n"
                      "    int trades[4] = {MINER, SOLDIER,\n"
                      "                     SCOUT, BUILDER};\n"
                      "    int rat = 0;\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        int order = ler();\n"
                      "        int f = trades[ler()];\n"
                      "        if (order == 1) {\n"
                      "            rat |= f;\n"
                      "        } else if (order == 2) {\n"
                      "            // What if it did not have the trade?\n"
                      "            rat ^= f;\n"
                      "        } else if (order == 3) {\n"
                      "            rat ^= f;\n"
                      "        } else {\n"
                      "            printf(\"%d \", (rat & f) != 0);\n"
                      "        }\n"
                      "    }\n"
                      "\n"
                      "    printf(\"\\nFlags: %d\\n\", rat);\n"
                      "    return 0;\n"
                      "}\n",
        .make = habilidades_make, .expect = habilidades_expect, .need = NEED_BITS, .par = 88,
    },
    {
        .id = "frequencia", .act = 4, .concept = CONCEPT_BITS,
        .title = {"Frequência perdida", "Lost frequency"},
        .brief = {"O rádio põe três números em cada sinal: bits 0 a 3, a origem; 4 a 6, o canal; 7 a 13, a força. O "
                  "resto é ruído. Leia n sinais e mostre os três de cada um, numa linha: \"5 3 26\".",
                  "The radio packs three numbers in each signal: bits 0 to 3, the source; 4 to 6, the channel; 7 to 13, "
                  "the strength. The rest is noise. Read n signals and print the three of each on a line: \"5 3 26\"."},
        .hint = {"Primeiro traga o campo para a casa 0, depois corte o que sobrou: (sinal >> 4) & 7. A máscara de 3 bits "
                 "é 7, a de 4 é 15 e a de 7 é 127.",
                 "First bring the field to place 0, then cut what is left: (signal >> 4) & 7. The mask of 3 bits is 7, "
                 "of 4 is 15 and of 7 is 127."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        int sinal = ler();\n"
                   "        // [ruído 15-14][força 13-7]\n"
                   "        // [canal 6-4][origem 3-0]\n"
                   "        int origem = sinal & 15;\n"
                   "        int canal = sinal & (7 << 4);\n"
                   "        int forca = (sinal >> 7) & 127;\n"
                   "        printf(\"%d %d %d\\n\", origem, canal, forca);\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        int signal = ler();\n"
                      "        // [noise 15-14][strength 13-7]\n"
                      "        // [channel 6-4][source 3-0]\n"
                      "        int source = signal & 15;\n"
                      "        int channel = signal & (7 << 4);\n"
                      "        int strength = (signal >> 7) & 127;\n"
                      "        printf(\"%d %d %d\\n\", source, channel, strength);\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = frequencia_make, .expect = frequencia_expect, .need = NEED_BITS, .par = 38,
    },
    {
        .id = "colonia", .act = 7, .concept = CONCEPT_BITS,
        .title = {"A colônia compactada", "The packed colony"},
        .brief = {"Cada rato está num de quatro estados, e dois bits bastam: 16 ratos num unsigned. Escreva void "
                  "muda(unsigned *mapa, int rato, unsigned estado): o rato r mora nos bits 2r e 2r + 1.",
                  "Each rat is in one of four states, and two bits are enough: 16 rats in one unsigned. Write void "
                  "muda(unsigned *mapa, int rato, unsigned estado): rat r lives in bits 2r and 2r + 1."},
        .hint = {"São dois passos: apagar o estado antigo, *mapa &= ~(3u << casa), e só então acender o novo, *mapa |= "
                 "estado << casa.",
                 "It takes two steps: put out the old state, *mapa &= ~(3u << place), and only then light the new one, "
                 "*mapa |= estado << place."},
        .starter = "// 0 dorme, 1 anda, 2 come, 3 foge\n"
                   "void muda(unsigned *mapa, int rato,\n"
                   "          unsigned estado) {\n"
                   "    int casa = 2 * rato;\n"
                   "    // O estado de antes ainda está lá.\n"
                   "    *mapa |= estado << casa;\n"
                   "}\n",
        .starter_en = "// 0 sleeps, 1 walks, 2 eats, 3 runs away\n"
                      "void muda(unsigned *mapa, int rato,\n"
                      "          unsigned estado) {\n"
                      "    int place = 2 * rato;\n"
                      "    // The state it had is still there.\n"
                      "    *mapa |= estado << place;\n"
                      "}\n",
        .function = "muda", FILES(colonia_files),
        .make = colonia_make, .expect = colonia_expect, .need = NEED_BITS, .par = 155,
    },
    {
        .id = "visitadas", .act = 7, .concept = CONCEPT_BITS,
        .title = {"O labirinto binário", "The binary maze"},
        .brief = {"Um labirinto de 8 por 8 tem 64 casas: cabem em dois unsigned. Escreva int visita(unsigned *bits, int "
                  "casa): devolve 1 se é a primeira vez na casa (0 a 63), 0 se ela já foi vista, e a marca.",
                  "An 8 by 8 maze has 64 cells: they fit in two unsigned. Write int visita(unsigned *bits, int casa): it "
                  "returns 1 if this is the first time in the cell (0 to 63), 0 if it was seen before, and marks it."},
        .hint = {"Cada unsigned guarda 32 casas. A casa 35 está em bits[35 / 32], no bit 35 % 32. Veja se ele está aceso "
                 "antes de acendê-lo.",
                 "Each unsigned keeps 32 cells. Cell 35 is in bits[35 / 32], at bit 35 % 32. Check whether it is lit "
                 "before lighting it."},
        .starter = "int visita(unsigned *bits, int casa) {\n"
                   "    unsigned m = 1u << casa % 32;\n"
                   "    // Em qual dos dois unsigned ela mora?\n"
                   "    if (bits[0] & m) {\n"
                   "        return 0;\n"
                   "    }\n"
                   "    bits[0] |= m;\n"
                   "    return 1;\n"
                   "}\n",
        .starter_en = "int visita(unsigned *bits, int casa) {\n"
                      "    unsigned m = 1u << casa % 32;\n"
                      "    // In which of the two unsigned is it?\n"
                      "    if (bits[0] & m) {\n"
                      "        return 0;\n"
                      "    }\n"
                      "    bits[0] |= m;\n"
                      "    return 1;\n"
                      "}\n",
        .function = "visita", FILES(visitadas_files),
        .make = visitadas_make, .expect = visitadas_expect, .need = NEED_BITS, .par = 145,
    },
};
