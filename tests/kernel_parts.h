#ifndef RATOS_KERNEL_TEST_PARTS_H
#define RATOS_KERNEL_TEST_PARTS_H

/* A player's answers to the missions of act 11, in the order of
 * kernel/parts.h: the unit tests and kernel_export build a RatKernel
 * with them. */
#define CELL_ANSWER "#include \"video.h\"\nuint16_t celula(char c, int cor) { return cor << 8 | (unsigned char)c; }\n"
#define WRITE_ANSWER "#include \"video.h\"\nint escreve(uint16_t *tela, int pos, const char *s, int cor) {\n" \
    "    for (int i = 0; s[i] != 0 && pos < COLUNAS * LINHAS; i++) {\n" \
    "        if (s[i] == '\\n') { pos = (pos / COLUNAS + 1) * COLUNAS; }\n" \
    "        else { tela[pos++] = celula(s[i], cor); }\n    }\n    return pos;\n}\n"
#define NUMBER_ANSWER "#include \"video.h\"\nvoid numero(unsigned n, int base, char *out) {\n" \
    "    char t[32];\n    int k = 0;\n    do { t[k++] = \"0123456789ABCDEF\"[n % base]; n /= base; } while (n > 0);\n" \
    "    while (k > 0) { *out++ = t[--k]; }\n    *out = 0;\n}\n"
#define SCROLL_ANSWER "#include \"video.h\"\nvoid rola(uint16_t *tela, int cor) {\n" \
    "    int fim = COLUNAS * (LINHAS - 1);\n    for (int i = 0; i < fim; i++) { tela[i] = tela[i + COLUNAS]; }\n" \
    "    for (int x = 0; x < COLUNAS; x++) { tela[fim + x] = celula(' ', cor); }\n}\n"
#define PANIC_ANSWER "#include \"video.h\"\n" \
    "void panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha) {\n" \
    "    char texto[33];\n    for (int i = 0; i < COLUNAS * LINHAS; i++) { tela[i] = celula(' ', PANICO); }\n" \
    "    int pos = escreve(tela, 0, motivo, PANICO);\n    pos = escreve(tela, pos, \"\\n\", PANICO);\n" \
    "    pos = escreve(tela, pos, arquivo, PANICO);\n    pos = escreve(tela, pos, \":\", PANICO);\n" \
    "    numero(linha, 10, texto);\n    escreve(tela, pos, texto, PANICO);\n}\n"
#define ENTRY_ANSWER "#include \"aparelhos.h\"\nvoid entrada(Entrada *e, uint32_t rotina) {\n" \
    "    e->baixo = rotina & 0xFFFF;\n    e->seletor = CODIGO;\n    e->tipo = INTERRUPCAO;\n    e->alto = rotina >> 16;\n}\n"
#define CLOCK_ANSWER "#include \"aparelhos.h\"\nvoid relogio(unsigned batidas, char *out) {\n" \
    "    unsigned s = batidas / BATIDAS;\n    unsigned partes[3] = {s / 3600 % 24, s / 60 % 60, s % 60};\n" \
    "    for (int i = 0; i < 3; i++) {\n        *out++ = '0' + partes[i] / 10;\n        *out++ = '0' + partes[i] % 10;\n" \
    "        *out++ = i < 2 ? ':' : 0;\n    }\n}\n"
#define KEY_ANSWER "#include \"aparelhos.h\"\nchar tecla(int codigo, bool *shift) {\n" \
    "    bool soltou = codigo & SOLTOU;\n    codigo &= ~SOLTOU;\n" \
    "    if (codigo == SHIFT_ESQUERDO || codigo == SHIFT_DIREITO) { *shift = !soltou; return 0; }\n" \
    "    if (soltou || codigo >= TECLAS) { return 0; }\n    char c = TECLADO[codigo];\n    if (c == SEM_LETRA) { return 0; }\n" \
    "    return *shift && c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;\n}\n"
#define KERNEL_ANSWERS \
    {CELL_ANSWER, WRITE_ANSWER, NUMBER_ANSWER, SCROLL_ANSWER, PANIC_ANSWER, ENTRY_ANSWER, CLOCK_ANSWER, KEY_ANSWER}

#endif
