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

#endif
