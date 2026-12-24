/* Act 11: the functions that put text on the screen of the RatKernel. What
 * passes here is compiled for QEMU as it is (see src/kernel), so it may
 * use nothing that needs a system underneath. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "core/kernel_screen.h"

/* --- celula ------------------------------------------------------------------- */

static const VmFile celula_files[] = {
    {"video.h", "#pragma once\n"
                "#include <stdint.h>\n"
                "uint16_t celula(char c, int cor);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"video.h\"\n"
                "int main(void) {\n"
                "    int letra = ler();\n"
                "    int cor = ler();\n"
                "    printf(\"0x%04X\\n\", celula((char)letra, cor));\n"
                "    return 0;\n"
                "}\n"},
};

static void celula_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {'R', 10}}, {2, {'a', 15}}, {2, {' ', 0x1F}}, {2, {130, 10}}, {2, {219, 0xF0}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 32, 255));
        case_add(in, case_pick(rng, 1, 255));
    }
}

static void celula_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "0x%04X\n", screen_cell((int)in->v[0], (int)in->v[1]));
}

/* --- escreve ------------------------------------------------------------------ */

static const VmFile escreve_files[] = {
    {"video.h", "#pragma once\n"
                "#include <stdint.h>\n"
                "enum { COLUNAS = 8, LINHAS = 4 };\n"
                "uint16_t celula(char c, int cor);\n"
                "int escreve(uint16_t *tela, int pos, const char *s, int cor);\n"},
    {"celula.c", "#include \"video.h\"\n"
                 "uint16_t celula(char c, int cor) { return (uint16_t)(cor << 8 | (unsigned char)c); }\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"video.h\"\n"
                "int main(void) {\n"
                "    uint16_t tela[COLUNAS * LINHAS];\n"
                "    char texto[24];\n"
                "    int pos = ler();\n"
                "    int cor = ler();\n"
                "    int n = ler();\n"
                "    int pintadas = 0;\n"
                "    for (int i = 0; i < n; i++) { texto[i] = (char)ler(); }\n"
                "    texto[n] = 0;\n"
                "    for (int i = 0; i < COLUNAS * LINHAS; i++) { tela[i] = 0x072E; }\n"
                "    pos = escreve(tela, pos, texto, cor);\n"
                "    for (int i = 0; i < COLUNAS * LINHAS; i++) {\n"
                "        int letra = tela[i] & 0xFF;\n"
                "        putchar(letra < 32 ? '?' : letra);\n"
                "        if (i % COLUNAS == COLUNAS - 1) { putchar('\\n'); }\n"
                "        pintadas += tela[i] >> 8 == cor;\n"
                "    }\n"
                "    printf(\"Pintadas: %d\\nPos: %d\\n\", pintadas, pos);\n"
                "    return 0;\n"
                "}\n"},
};

static void escreve_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {0, 10, 2, 'O', 'K'}},       {7, {30, 14, 4, 'R', 'A', 'T', 'O'}}, {6, {2, 10, 3, 'R', '\n', '7'}},
        {5, {8, 10, 2, '\n', 'R'}},      {6, {25, 15, 3, 'A', '\n', 'B'}}, {3, {5, 10, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    case_add(in, case_pick(rng, 0, SCREEN_CELLS - 1));
    case_add(in, case_pick(rng, 8, 15));
    int n = case_pick(rng, 1, 20);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 5) == 0 ? '\n' : case_pick(rng, 'A', 'Z'));
    }
}

static void escreve_expect(const MissionInput *in, char *out, size_t size)
{
    screen_print(in, (ScreenHabit){.breaks = true, .stops = true}, out, size);
}

/* --- numero ------------------------------------------------------------------- */

static const VmFile numero_files[] = {
    {"video.h", "#pragma once\n"
                "void numero(unsigned n, int base, char *out);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"video.h\"\n"
                "int main(void) {\n"
                "    char texto[33];\n"
                "    unsigned n = ler();\n"
                "    int base = ler();\n"
                "    numero(n, base, texto);\n"
                "    printf(\"%s\\n\", texto);\n"
                "    return 0;\n"
                "}\n"},
};

static void numero_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {1987, 10}}, {2, {0, 10}}, {2, {255, 16}}, {2, {5, 2}}, {2, {100, 10}}, {2, {-1, 16}}, {2, {-1, 2}}};
    static const int bases[] = {2, 8, 10, 16};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 1000000));
        case_add(in, bases[case_pick(rng, 0, 3)]);
    }
}

static void numero_expect(const MissionInput *in, char *out, size_t size)
{
    char text[33];
    screen_number((uint32_t)in->v[0], (int)in->v[1], text);
    snprintf(out, size, "%s\n", text);
}

/* --- rola --------------------------------------------------------------------- */

static const VmFile rola_files[] = {
    {"video.h", "#pragma once\n"
                "#include <stdint.h>\n"
                "enum { COLUNAS = 8, LINHAS = 4 };\n"
                "uint16_t celula(char c, int cor);\n"
                "void rola(uint16_t *tela, int cor);\n"},
    {"celula.c", "#include \"video.h\"\n"
                 "uint16_t celula(char c, int cor) { return (uint16_t)(cor << 8 | (unsigned char)c); }\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"video.h\"\n"
                "int main(void) {\n"
                "    uint16_t tela[COLUNAS * LINHAS];\n"
                "    int cor = ler();\n"
                "    int letra = ler();\n"
                "    for (int i = 0; i < COLUNAS * LINHAS; i++) {\n"
                "        tela[i] = celula((char)('A' + (letra + i) % 26), 1 + i / COLUNAS);\n"
                "    }\n"
                "    rola(tela, cor);\n"
                "    for (int y = 0; y < LINHAS; y++) {\n"
                "        for (int x = 0; x < COLUNAS; x++) {\n"
                "            int c = tela[y * COLUNAS + x] & 0xFF;\n"
                "            putchar(c == ' ' ? '.' : c < 32 ? '?' : c);\n"
                "        }\n"
                "        printf(\" cor %d\\n\", tela[y * COLUNAS] >> 8);\n"
                "    }\n"
                "    return 0;\n"
                "}\n"},
};

static void rola_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {15, 0}}, {2, {10, 5}}, {2, {0x4F, 20}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 8, 255));
        case_add(in, case_pick(rng, 0, 25));
    }
}

static void rola_expect(const MissionInput *in, char *out, size_t size)
{
    screen_roll(in, ROLL_WHOLE, out, size);
}

/* --- panico ------------------------------------------------------------------- */

static const VmFile panico_files[] = {
    {"video.h", "#pragma once\n"
                "#include <stdint.h>\n"
                "enum { COLUNAS = 16, LINHAS = 4 };\n"
                "enum { PANICO = 0x4F };\n"
                "uint16_t celula(char c, int cor);\n"
                "int escreve(uint16_t *tela, int pos, const char *s, int cor);\n"
                "void numero(unsigned n, int base, char *out);\n"
                "void panico(uint16_t *tela, const char *motivo,\n"
                "            const char *arquivo, int linha);\n"},
    {"tela.c", "#include \"video.h\"\n"
               "uint16_t celula(char c, int cor) { return (uint16_t)(cor << 8 | (unsigned char)c); }\n"
               "int escreve(uint16_t *tela, int pos, const char *s, int cor) {\n"
               "    for (; *s != 0 && pos < COLUNAS * LINHAS; s++) {\n"
               "        if (*s == '\\n') { pos = (pos / COLUNAS + 1) * COLUNAS; }\n"
               "        else { tela[pos++] = celula(*s, cor); }\n"
               "    }\n"
               "    return pos;\n"
               "}\n"
               "void numero(unsigned n, int base, char *out) {\n"
               "    int k = 1;\n"
               "    for (unsigned m = n; m >= (unsigned)base; m /= base) { k++; }\n"
               "    out[k] = 0;\n"
               "    while (k > 0) { out[--k] = \"0123456789ABCDEF\"[n % base]; n /= base; }\n"
               "}\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"video.h\"\n"
                "int main(void) {\n"
                "    static const char *const arquivos[] = {\"a.c\", \"disco.c\", \"kernel.c\"};\n"
                "    uint16_t tela[COLUNAS * LINHAS];\n"
                "    char motivo[COLUNAS];\n"
                "    int linha = ler();\n"
                "    int arquivo = ler();\n"
                "    int n = ler();\n"
                "    int fora = 0;\n"
                "    for (int i = 0; i < n; i++) { motivo[i] = (char)ler(); }\n"
                "    motivo[n] = 0;\n"
                "    for (int i = 0; i < COLUNAS * LINHAS; i++) { tela[i] = celula('x', 10); }\n"
                "    panico(tela, motivo, arquivos[arquivo], linha);\n"
                "    for (int i = 0; i < COLUNAS * LINHAS; i++) {\n"
                "        int c = tela[i] & 0xFF;\n"
                "        putchar(c == ' ' ? '.' : c < 32 ? '?' : c);\n"
                "        if (i % COLUNAS == COLUNAS - 1) { putchar('\\n'); }\n"
                "        fora += tela[i] >> 8 != PANICO;\n"
                "    }\n"
                "    printf(\"Fora da cor: %d\\n\", fora);\n"
                "    return 0;\n"
                "}\n"},
};

static void panico_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {42, 2, 5, 'D', 'I', 'S', 'C', 'O'}}, {6, {7, 0, 3, 'R', 'A', 'T'}}, {7, {1987, 1, 4, 'F', 'I', 'M', '!'}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    case_add(in, case_pick(rng, 1, 9999));
    case_add(in, case_pick(rng, 0, 2));
    int n = case_pick(rng, 1, PANIC_COLUMNS - 1);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 'A', 'Z'));
    }
}

static void panico_expect(const MissionInput *in, char *out, size_t size)
{
    screen_panic(in, (PanicHabit){.clears = true, .breaks = true, .where = true}, out, size);
}

const Mission kernel_missions[KERNEL_MISSIONS] = {
    {
        .id = "celula", .act = 11, .concept = CONCEPT_BITS,
        .title = {"Uma célula da tela", "A cell of the screen"},
        .brief = {"Peça 1 do RatKernel. Na tela de texto da VGA, cada célula é um número de 16 bits: a letra nos 8 bits de "
                  "baixo, a cor nos 8 de cima. Escreva celula(c, cor), que junta os dois. celula('R', 10) é 0x0A52.",
                  "Part 1 of the RatKernel. On the VGA text screen, each cell is a 16-bit number: the letter in the low 8 "
                  "bits, the color in the high 8. Write celula(c, color), which joins the two. celula('R', 10) is 0x0A52."},
        .hint = {"return cor << 8 | (unsigned char)c; char tem sinal: sem a conversão, uma letra acima de 127 vira "
                 "negativa e apaga a cor.",
                 "return color << 8 | (unsigned char)c; char is signed: without the cast, a letter above 127 turns "
                 "negative and wipes the color."},
        .function = "celula",
        .starter = "#include \"video.h\"\n"
                   "\n"
                   "uint16_t celula(char c, int cor) {\n"
                   "    // Falta a cor, nos 8 bits de cima.\n"
                   "    return c;\n"
                   "}\n",
        .starter_en = "#include \"video.h\"\n"
                      "\n"
                      "uint16_t celula(char c, int color) {\n"
                      "    // The color is missing, in the high 8 bits.\n"
                      "    return c;\n"
                      "}\n",
        FILES(celula_files),
        .make = celula_make, .expect = celula_expect, .need = NEED_FREESTANDING, .par = 10,
    },
    {
        .id = "escreve", .act = 11, .concept = CONCEPT_POINTERS,
        .title = {"A tela é memória", "The screen is memory"},
        .brief = {"Peça 2. tela aponta para COLUNAS * LINHAS células em fila; gravar numa delas a mostra. Escreva o texto s a "
                  "partir da célula pos e devolva a posição seguinte. '\\n' vai para o começo da próxima linha. No fim da tela, "
                  "pare. Aqui a tela tem 8 x 4; no kernel, 80 x 25.",
                  "Part 2. tela points to COLUNAS * LINHAS cells in a row; writing to one shows it. Write the text s from "
                  "cell pos on and return the next position. '\\n' goes to the start of the next line. At the end of the "
                  "screen, stop. Here the screen is 8 x 4; in the kernel, 80 x 25."},
        .hint = {"A linha de pos é pos / COLUNAS, então o '\\n' faz pos = (pos / COLUNAS + 1) * COLUNAS. O laço continua "
                 "enquanto s[i] != 0 && pos < COLUNAS * LINHAS.",
                 "The row of pos is pos / COLUNAS, so '\\n' does pos = (pos / COLUNAS + 1) * COLUNAS. The loop goes on "
                 "while s[i] != 0 && pos < COLUNAS * LINHAS."},
        .starter = "#include \"video.h\"\n"
                   "\n"
                   "int escreve(uint16_t *tela, int pos,\n"
                   "            const char *s, int cor) {\n"
                   "    for (int i = 0; s[i] != 0; i++) {\n"
                   "        // E se s[i] for '\\n'?\n"
                   "        tela[pos] = celula(s[i], cor);\n"
                   "        pos++;\n"
                   "    }\n"
                   "    return pos;\n"
                   "}\n",
        .starter_en = "#include \"video.h\"\n"
                      "\n"
                      "int escreve(uint16_t *screen, int pos,\n"
                      "            const char *s, int color) {\n"
                      "    for (int i = 0; s[i] != 0; i++) {\n"
                      "        // And if s[i] is '\\n'?\n"
                      "        screen[pos] = celula(s[i], color);\n"
                      "        pos++;\n"
                      "    }\n"
                      "    return pos;\n"
                      "}\n",
        FILES(escreve_files),
        .make = escreve_make, .expect = escreve_expect, .need = NEED_FREESTANDING, .par = 600,
    },
    {
        .id = "numero", .act = 11, .concept = CONCEPT_ALGORITHMS,
        .title = {"Um número sem printf", "A number without printf"},
        .brief = {"Peça 3. No kernel não há printf. Escreva em out os algarismos de n na base pedida (de 2 a 16), com A a F "
                  "depois do 9, e o '\\0' no fim. numero(1987, 10, out) deixa \"1987\"; numero(255, 16, out), \"FF\".",
                  "Part 3. There is no printf in the kernel. Write into out the digits of n in the given base (2 to 16), with "
                  "A to F after 9, and the '\\0' at the end. numero(1987, 10, out) leaves \"1987\"; numero(255, 16, out), "
                  "\"FF\"."},
        .hint = {"n % base é o último algarismo e n /= base o tira. Eles saem ao contrário: guarde num char t[32] e copie de "
                 "trás para frente. Um do/while faz o 0 render um algarismo.",
                 "n % base is the last digit and n /= base takes it out. They come out backwards: keep them in a char t[32] "
                 "and copy from the end. A do/while makes 0 yield one digit."},
        .function = "numero",
        .starter = "#include \"video.h\"\n"
                   "\n"
                   "void numero(unsigned n, int base, char *out) {\n"
                   "    // Só o último algarismo, e só até 9.\n"
                   "    out[0] = (char)('0' + n % base);\n"
                   "    out[1] = 0;\n"
                   "}\n",
        .starter_en = "#include \"video.h\"\n"
                      "\n"
                      "void numero(unsigned n, int base, char *out) {\n"
                      "    // Only the last digit, and only up to 9.\n"
                      "    out[0] = (char)('0' + n % base);\n"
                      "    out[1] = 0;\n"
                      "}\n",
        FILES(numero_files),
        .make = numero_make, .expect = numero_expect, .need = NEED_FREESTANDING, .par = 110,
    },
    {
        .id = "rola", .act = 11, .concept = CONCEPT_ARRAYS,
        .title = {"A tela rola", "The screen scrolls"},
        .brief = {"Peça 4. A tela encheu, e ainda há o que dizer. Escreva rola(tela, cor): cada linha sobe uma, a primeira "
                  "some, e a última fica em branco, com celula(' ', cor) em todas as COLUNAS. Aqui a tela tem 8 x 4.",
                  "Part 4. The screen is full, and there is more to say. Write rola(tela, color): each row moves up one, the "
                  "first is gone, and the last is blank, with celula(' ', color) in all COLUNAS. Here the screen is 8 x 4."},
        .hint = {"A célula de baixo de i é i + COLUNAS. Copie de cima para baixo, só até a penúltima linha, e depois limpe de "
                 "COLUNAS * (LINHAS - 1) até o fim.",
                 "The cell below i is i + COLUNAS. Copy from top to bottom, only up to the row before last, and then clear "
                 "from COLUNAS * (LINHAS - 1) to the end."},
        .starter = "#include \"video.h\"\n"
                   "\n"
                   "void rola(uint16_t *tela, int cor) {\n"
                   "    int fim = COLUNAS * (LINHAS - 1);\n"
                   "    for (int i = 0; i < fim; i++) {\n"
                   "        tela[i] = tela[i + COLUNAS];\n"
                   "    }\n"
                   "    // E a última linha?\n"
                   "}\n",
        .starter_en = "#include \"video.h\"\n"
                      "\n"
                      "void rola(uint16_t *screen, int color) {\n"
                      "    int end = COLUNAS * (LINHAS - 1);\n"
                      "    for (int i = 0; i < end; i++) {\n"
                      "        screen[i] = screen[i + COLUNAS];\n"
                      "    }\n"
                      "    // What about the last row?\n"
                      "}\n",
        FILES(rola_files),
        .make = rola_make, .expect = rola_expect, .need = NEED_FREESTANDING, .par = 600,
    },
    {
        .id = "panico", .act = 11, .concept = CONCEPT_FUNCTIONS,
        .title = {"Pânico no kernel", "Kernel panic"},
        .brief = {"Peça 5. Num erro sem volta, o kernel para e diz onde. Em panico, pinte a tela com celula(' ', PANICO). "
                  "O motivo, que sempre cabe, vai na linha 1; arquivo:linha, como kernel.c:42, na 2.",
                  "Part 5. At an error with no way back, the kernel stops and says where. In panico, paint the screen with "
                  "celula(' ', PANICO). The reason, which always fits, goes on row 1; file:line, as in kernel.c:42, on 2."},
        .hint = {"escreve devolve onde parou: pos = escreve(tela, pos, \"\\n\", PANICO) vai para a linha seguinte. Depois vêm o "
                 "arquivo, \":\" e o texto que numero(linha, 10, texto) deixa num char texto[33].",
                 "escreve returns where it stopped: pos = escreve(screen, pos, \"\\n\", PANICO) goes to the next row. Then come "
                 "the file, \":\" and the text that numero(line, 10, text) leaves in a char text[33]."},
        .starter = "#include \"video.h\"\n"
                   "\n"
                   "void panico(uint16_t *tela, const char *motivo,\n"
                   "            const char *arquivo, int linha) {\n"
                   "    for (int i = 0; i < COLUNAS * LINHAS; i++) {\n"
                   "        tela[i] = celula(' ', PANICO);\n"
                   "    }\n"
                   "    escreve(tela, 0, motivo, PANICO);\n"
                   "    // Falta dizer onde: arquivo:linha\n"
                   "}\n",
        .starter_en = "#include \"video.h\"\n"
                      "\n"
                      "void panico(uint16_t *screen, const char *reason,\n"
                      "            const char *file, int line) {\n"
                      "    for (int i = 0; i < COLUNAS * LINHAS; i++) {\n"
                      "        screen[i] = celula(' ', PANICO);\n"
                      "    }\n"
                      "    escreve(screen, 0, reason, PANICO);\n"
                      "    // Still to say where: file:line\n"
                      "}\n",
        FILES(panico_files),
        .make = panico_make, .expect = panico_expect, .need = NEED_FREESTANDING, .par = 1400,
    },
};
