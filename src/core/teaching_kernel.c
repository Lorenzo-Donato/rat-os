/* Slips and texts of act 11, the player's part of the RatKernel. */
#include <stdio.h>
#include <string.h>

#include "core/kernel_screen.h"
#include "core/teaching_parts.h"

/* --- celula ------------------------------------------------------------------- */

OUTPUT(celula_signed)
{
    int c = (int)in->v[0] > 127 ? (int)in->v[0] - 256 : (int)in->v[0];
    snprintf(out, size, "0x%04X\n", ((unsigned)in->v[1] << 8 | (unsigned)c) & 0xFFFF);
}
OUTPUT(celula_plain) { snprintf(out, size, "0x%04X\n", (unsigned)in->v[0] | (in->v[0] > 127 ? 0xFF00u : 0u)); }
OUTPUT(celula_swapped) { snprintf(out, size, "0x%04X\n", screen_cell((int)in->v[1], (int)in->v[0])); }

static const Slip celula_slips[] = {
    {celula_plain,
     {"Onde a cor entrou na conta?", "Where did the color go into it?"},
     {"Só a letra chegou à célula. A cor sobe 8 casas com cor << 8, e | junta as duas.", "Only the letter reached the cell. The color moves up 8 places with color << 8, and | joins the two."}},
    {celula_signed,
     {"Quanto vale o char de código 130?", "What is the value of the char with code 130?"},
     {"char tem sinal: 130 vira -126, que em 16 bits é 0xFF82, e os bits acesos em cima apagam a cor. Converta c para unsigned char antes de juntar.",
      "char is signed: 130 turns into -126, which is 0xFF82 in 16 bits, and the lit bits on top wipe the color. Cast c to unsigned char before joining."}},
    {celula_swapped,
     {"Quem fica nos 8 bits de cima?", "Which one goes in the high 8 bits?"},
     {"A letra e a cor trocaram de lugar. A cor é que sobe 8 casas.", "The letter and the color traded places. It is the color that moves up 8 places."}},
};

static void celula_explain(const MissionInput *in, char *out, size_t size)
{
    int c = (int)in->v[0], color = (int)in->v[1];
    snprintf(out, size, tell_english() ? "The color %d is 0x%02X, the letter %d is 0x%02X: together, 0x%04X."
                                       : "A cor %d é 0x%02X, a letra %d é 0x%02X: juntas, 0x%04X.",
             color, (unsigned)color, c, (unsigned)c, screen_cell(c, color));
}

/* --- escreve ------------------------------------------------------------------ */

OUTPUT(escreve_letter) { screen_print(in, (ScreenHabit){.stops = true}, out, size); }
OUTPUT(escreve_drops) { screen_print(in, (ScreenHabit){.drops = true, .stops = true}, out, size); }
OUTPUT(escreve_last) { screen_print(in, (ScreenHabit){.breaks = true}, out, size); }

static const Slip escreve_slips[] = {
    {escreve_letter,
     {"O '\\n' é uma letra para desenhar?", "Is '\\n' a letter to draw?"},
     {"O '\\n' foi parar numa célula, como as letras. Ele não se desenha: só muda pos para o começo da próxima linha.",
      "The '\\n' ended up in a cell, like the letters. It is not drawn: it only moves pos to the start of the next line."}},
    {escreve_drops,
     {"Depois do '\\n', em que coluna a próxima letra cai?", "After '\\n', in which column does the next letter land?"},
     {"Somar COLUNAS desce uma linha, mas fica na mesma coluna. A linha nova começa na coluna 0: (pos / COLUNAS + 1) * COLUNAS.",
      "Adding COLUNAS goes one row down, but stays in the same column. The new row starts at column 0: (pos / COLUNAS + 1) * COLUNAS."}},
    {escreve_last,
     {"O que acontece com o texto que não cabe?", "What happens to the text that does not fit?"},
     {"As letras a mais foram parar na última célula. Quando a tela acaba, pare, e devolva COLUNAS * LINHAS.",
      "The extra letters ended up in the last cell. When the screen ends, stop, and return COLUNAS * LINHAS."}},
};

static void escreve_explain(const MissionInput *in, char *out, size_t size)
{
    char text[64];
    size_t used = 0;
    text[0] = 0;
    for (int i = 3; i < in->count && used + 3 < sizeof text; i++) {
        used += (size_t)(in->v[i] == '\n' ? snprintf(text + used, sizeof text - used, "\\n")
                                          : snprintf(text + used, sizeof text - used, "%c", (char)in->v[i]));
    }
    int pos = (int)in->v[0];
    snprintf(out, size, tell_english() ? "\"%s\" from cell %d on: row %d, column %d. The screen ends at %d."
                                       : "\"%s\" a partir da célula %d: linha %d, coluna %d. A tela acaba em %d.",
             text, pos, pos / SCREEN_COLUMNS, pos % SCREEN_COLUMNS, SCREEN_CELLS);
}

/* --- numero ------------------------------------------------------------------- */

OUTPUT(numero_backwards)
{
    char text[33];
    screen_number((uint32_t)in->v[0], (int)in->v[1], text);
    for (size_t i = 0, n = strlen(text); i < n / 2; i++) {
        char t = text[i];
        text[i] = text[n - 1 - i];
        text[n - 1 - i] = t;
    }
    snprintf(out, size, "%s\n", text);
}

OUTPUT(numero_last)
{
    snprintf(out, size, "%c\n", (char)('0' + (uint32_t)in->v[0] % (uint32_t)in->v[1]));
}

OUTPUT(numero_empty)
{
    char text[33] = "";
    if (in->v[0] != 0) {
        screen_number((uint32_t)in->v[0], (int)in->v[1], text);
    }
    snprintf(out, size, "%s\n", text);
}

OUTPUT(numero_symbols)
{
    char text[33];
    screen_number((uint32_t)in->v[0], (int)in->v[1], text);
    for (char *p = text; *p != 0; p++) {
        *p = (char)(*p >= 'A' ? '9' + 1 + (*p - 'A') : *p);
    }
    snprintf(out, size, "%s\n", text);
}

static const Slip numero_slips[] = {
    {numero_last,
     {"E os outros algarismos?", "What about the other digits?"},
     {"n % base é só o último. n /= base o tira, e o resto da nova conta é o anterior: repita até n chegar a 0.",
      "n % base is only the last one. n /= base takes it out, and the next remainder is the one before: repeat until n gets to 0."}},
    {numero_backwards,
     {"Qual algarismo n % base dá primeiro?", "Which digit does n % base give first?"},
     {"O resto dá os algarismos do último para o primeiro. Guarde-os e copie para out começando pelo fim.",
      "The remainder gives the digits from last to first. Keep them and copy to out starting from the end."}},
    {numero_empty,
     {"Quantas voltas o laço dá quando n é 0?", "How many turns does the loop take when n is 0?"},
     {"Com n igual a 0, o while não roda nenhuma vez e sai um texto vazio. O do/while roda uma vez e grava o '0'.",
      "With n equal to 0, the while never runs and an empty text comes out. The do/while runs once and writes the '0'."}},
    {numero_symbols,
     {"Que caractere vem depois do '9' na tabela ASCII?", "Which character comes after '9' in the ASCII table?"},
     {"'0' + 10 é ':', não 'A'. As letras ficam em outro lugar da tabela: use \"0123456789ABCDEF\"[d].",
      "'0' + 10 is ':', not 'A'. The letters are elsewhere in the table: use \"0123456789ABCDEF\"[d]."}},
};

static void numero_explain(const MissionInput *in, char *out, size_t size)
{
    uint32_t n = (uint32_t)in->v[0], base = (uint32_t)in->v[1];
    char text[33];
    screen_number(n, (int)base, text);
    snprintf(out, size, tell_english() ? "%u / %u leaves %u: that is the last digit, %c. All of them: %s."
                                       : "%u / %u deixa resto %u: é o último algarismo, %c. Todos: %s.",
             (unsigned)n, (unsigned)base, (unsigned)(n % base), text[strlen(text) - 1], text);
}

const Teaching kernel_teachings[KERNEL_TEACHINGS] = {
    {"celula",
     {"Até aqui havia um sistema embaixo do seu programa. No kernel, não há: para uma letra aparecer, alguém grava um número na memória da tela. Esse número é uma célula, e montá-la é juntar dois campos de bits.",
      "Until now there was a system under your program. In the kernel there is none: for a letter to show, someone writes a number to the memory of the screen. That number is a cell, and making one is joining two fields of bits."},
     {"A cor sobe 8 casas e deixa zeros embaixo; a letra, sem sinal, ocupa só esses 8. Como os dois campos não se cruzam, | os junta sem estragar nenhum.",
      "The color moves up 8 places and leaves zeros below; the letter, unsigned, takes only those 8. As the two fields never cross, | joins them and spoils neither."},
     {"Com uma union de uint16_t e dois bytes: funciona aqui e no x86, mas depende da ordem dos bytes da máquina. Os deslocamentos não dependem.",
      "With a union of a uint16_t and two bytes: it works here and on x86, but depends on the byte order of the machine. Shifts do not."},
     SLIPS(celula_slips), celula_explain, false},
    {"escreve",
     {"No PC, a memória da tela começa em 0xB8000. O kernel passa esse endereço como tela, e o que você grava em tela[pos] aparece no vidro. É uma grade achatada, como em mapa_din: pos = y * COLUNAS + x.",
      "On a PC, the memory of the screen starts at 0xB8000. The kernel passes that address as tela, and what you write to tela[pos] shows on the glass. It is a flattened grid, as in mapa_din: pos = y * COLUNAS + x."},
     {"pos é sempre a próxima célula livre, e nunca passa do fim. Quem chama guarda o que você devolveu e continua dali: é assim que nasce um cursor.",
      "pos is always the next free cell, and never goes past the end. The caller keeps what you returned and goes on from there: that is how a cursor is born."},
     {"Guarde x e y em vez de pos: o '\\n' vira y++ e x = 0, e a célula é tela[y * COLUNAS + x]. No fim, devolva y * COLUNAS + x.",
      "Keep x and y instead of pos: '\\n' becomes y++ and x = 0, and the cell is tela[y * COLUNAS + x]. At the end, return y * COLUNAS + x."},
     SLIPS(escreve_slips), escreve_explain, true},
    {"numero",
     {"printf(\"%d\") esconde um pequeno algoritmo: tirar o último algarismo com o resto, dividir e repetir. No kernel ele é seu. Com a base como parâmetro, a mesma função mostra uma quantidade em decimal e um endereço em hexadecimal.",
      "printf(\"%d\") hides a small algorithm: take the last digit with the remainder, divide and repeat. In the kernel it is yours. With the base as a parameter, the same function shows an amount in decimal and an address in hexadecimal."},
     {"A cada volta, o que está guardado mais o n que resta formam o número inteiro. Quando n chega a 0, só falta desvirar. Com as três peças prontas, digite kernel na mesa.",
      "At each turn, what is kept plus the n that is left make up the whole number. When n gets to 0, only the reversing is left. With the three parts ready, type kernel at the desk."},
     {"Conte antes quantos algarismos há, ponha o '\\0' no lugar e grave de trás para frente direto em out, sem o vetor auxiliar.",
      "Count first how many digits there are, put the '\\0' in place and write from the end straight into out, without the spare array."},
     SLIPS(numero_slips), numero_explain, true},
};
