/* Solutions of the missions of act 11, the player's part of the RatKernel. */
#include "kernel_parts.h"
#include "trials.h"

const Trial kernel_trials[KERNEL_TRIALS] = {
    {"celula",
     {CELL_ANSWER, "#include \"video.h\"\nuint16_t celula(char c, int cor) { return (uint16_t)(cor * 256 + (c & 0xFF)); }\n"},
     "#include \"video.h\"\nuint16_t celula(char c, int cor) { return cor << 8 | c; }\n",
     "celula(130, 10)"},
    {"escreve",
     {WRITE_ANSWER,
      "#include \"video.h\"\nint escreve(uint16_t *tela, int pos, const char *s, int cor) {\n"
      "    int x = pos % COLUNAS, y = pos / COLUNAS;\n    while (*s && y < LINHAS) {\n"
      "        if (*s != '\\n') { tela[y * COLUNAS + x] = celula(*s, cor); x++; }\n"
      "        if (*s == '\\n' || x == COLUNAS) { x = 0; y++; }\n        s++;\n    }\n    return y * COLUNAS + x;\n}\n"},
     "#include \"video.h\"\nint escreve(uint16_t *tela, int pos, const char *s, int cor) {\n"
     "    for (; *s && pos < COLUNAS * LINHAS; s++) { if (*s == '\\n') pos += COLUNAS; else tela[pos++] = celula(*s, cor); }\n    return pos;\n}\n",
     "2, 10, 3, 82, 10, 55"},
    {"numero",
     {NUMBER_ANSWER,
      "#include \"video.h\"\nvoid numero(unsigned n, int base, char *out) {\n    int k = 1;\n"
      "    for (unsigned m = n; m >= base; m /= base) { k++; }\n    out[k] = 0;\n"
      "    while (k > 0) { int d = n % base; out[--k] = d < 10 ? '0' + d : 'A' + d - 10; n /= base; }\n}\n"},
     "#include \"video.h\"\nvoid numero(unsigned n, int base, char *out) {\n    char t[32];\n    int k = 0;\n"
     "    while (n > 0) { t[k++] = \"0123456789ABCDEF\"[n % base]; n /= base; }\n    while (k > 0) { *out++ = t[--k]; }\n    *out = 0;\n}\n",
     "numero(0, 10)"},
    {"rola",
     {SCROLL_ANSWER,
      "#include \"video.h\"\nvoid rola(uint16_t *tela, int cor) {\n    for (int y = 0; y < LINHAS; y++) {\n"
      "        for (int x = 0; x < COLUNAS; x++) {\n"
      "            tela[y * COLUNAS + x] = y + 1 < LINHAS ? tela[(y + 1) * COLUNAS + x] : celula(' ', cor);\n        }\n    }\n}\n"},
     "#include \"video.h\"\nvoid rola(uint16_t *tela, int cor) {\n    int fim = COLUNAS * (LINHAS - 1);\n"
     "    for (int i = fim - 1; i >= 0; i--) { tela[i] = tela[i + COLUNAS]; }\n"
     "    for (int x = 0; x < COLUNAS; x++) { tela[fim + x] = celula(' ', cor); }\n}\n",
     "15, 0"},
    {"panico",
     {PANIC_ANSWER,
      "#include \"video.h\"\nvoid panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha) {\n"
      "    char texto[33];\n    for (uint16_t *p = tela; p < tela + COLUNAS * LINHAS; p++) { *p = celula(' ', PANICO); }\n"
      "    numero(linha, 10, texto);\n    escreve(tela, 0, motivo, PANICO);\n    int pos = escreve(tela, COLUNAS, arquivo, PANICO);\n"
      "    escreve(tela, escreve(tela, pos, \":\", PANICO), texto, PANICO);\n}\n"},
     "#include \"video.h\"\nvoid panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha) {\n"
     "    char texto[33];\n    int pos = escreve(tela, 0, motivo, PANICO);\n    pos = escreve(tela, pos, \"\\n\", PANICO);\n"
     "    pos = escreve(tela, pos, arquivo, PANICO);\n    pos = escreve(tela, pos, \":\", PANICO);\n"
     "    numero(linha, 10, texto);\n    escreve(tela, pos, texto, PANICO);\n}\n",
     "42, 2, 5, 68, 73, 83, 67, 79"},
};
