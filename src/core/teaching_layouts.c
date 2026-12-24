/* Slips and texts of the missions on unions, aliasing and flexible arrays. */
#include <stdio.h>
#include <string.h>

#include "core/teaching_parts.h"

/* --- carga ------------------------------------------------------------------- */

/* Weighs each cargo with what a slip makes of a liter, and of a box. */
static void weights(const MissionInput *in, int (*water)(int halves), int (*box)(int w, int h), char *out, size_t size)
{
    int32_t grams[MISSION_INPUTS];
    for (int k = 0; k < in->v[0]; k++) {
        const int32_t *c = &in->v[1 + 3 * k];
        grams[k] = c[0] == 0 ? (int)c[1] * 200 : c[0] == 1 ? water((int)c[1]) : box((int)c[1], (int)c[2]);
    }
    tell_spaced(grams, (int)in->v[0], out, size);
}

static int water_right(int halves) { return halves * 500; }
static int water_as_pieces(int halves) { return (void)halves, 0; } /* the first bytes of 1.5 are zeros */
static int water_cut(int halves) { return halves / 2 * 1000; }
static int box_right(int w, int h) { return w * h * 10; }
static int box_as_pieces(int w, int h) { return (void)h, w * 200; }

OUTPUT(carga_all_cheese) { weights(in, water_as_pieces, box_as_pieces, out, size); }
OUTPUT(carga_cut) { weights(in, water_cut, box_right, out, size); }
OUTPUT(carga_box_cheese) { weights(in, water_right, box_as_pieces, out, size); }

static const Slip carga_slips[] = {
    {carga_all_cheese,
     {"O que há em u quando a etiqueta diz AGUA?",
      "What is in u when the label says AGUA?"},
     {"O programa lê pecas em toda carga. Os primeiros bytes de um double não são um número de peças: olhe c->tipo "
      "antes.",
      "The program reads pecas in every cargo. The first bytes of a double are not a number of pieces: look at c->tipo "
      "first."}},
    {carga_cut,
     {"Quando 1.5 vira int, o que se perde?",
      "When 1.5 becomes an int, what is lost?"},
     {"A conversão veio antes da conta: (int)1.5 é 1. Multiplique primeiro: (int)(c->u.litros * 1000).",
      "The conversion came before the sum: (int)1.5 is 1. Multiply first: (int)(c->u.litros * 1000)."}},
    {carga_box_cheese,
     {"A caixa também tem a sua etiqueta?",
      "Does the box have its label too?"},
     {"Queijo e água estão certos, mas a caixa foi pesada em peças. Falta CAIXA: largura * altura * 10.",
      "Cheese and water are right, but the box was weighed in pieces. CAIXA is missing: largura * altura * 10."}},
};

static void carga_explain(const MissionInput *in, char *out, size_t size)
{
    const bool en = tell_english();
    const int kind = (int)in->v[1], a = (int)in->v[2], b = (int)in->v[3];
    if (kind == 0) {
        snprintf(out, size, en ? "The first cargo is cheese: %d * 200 is %d." : "A primeira carga é queijo: %d * 200 dá %d.", a, a * 200);
    } else if (kind == 1) {
        snprintf(out, size, en ? "The first cargo is water: %.1f * 1000 is %d." : "A primeira carga é água: %.1f * 1000 dá %d.", a / 2.0, a * 500);
    } else {
        snprintf(out, size, en ? "The first cargo is a box: %d * %d * 10 is %d." : "A primeira carga é uma caixa: %d * %d * 10 dá %d.", a, b, a * b * 10);
    }
}

/* --- termometro -------------------------------------------------------------- */

OUTPUT(termometro_converted)
{
    out[0] = 0;
    for (int i = 1; i < in->count; i++) {
        const size_t used = strlen(out);
        snprintf(out + used, size - used, "%.1f ", (double)(float)(uint32_t)in->v[i]);
    }
}

static const Slip termometro_slips[] = {
    {termometro_converted,
     {"(float)bits muda o tipo ou muda os bytes?",
      "Does (float)bits change the type or the bytes?"},
     {"A conversão achou o float mais perto do número 1103626240. Aqui os bytes já são de um float: copie-os como estão, "
      "com memcpy.",
      "The conversion found the float nearest to the number 1103626240. Here the bytes already are a float's: copy them "
      "as they are, with memcpy."}},
};

static void termometro_explain(const MissionInput *in, char *out, size_t size)
{
    float f;
    memcpy(&f, &in->v[1], sizeof f);
    snprintf(out, size, tell_english() ? "The first signal is 0x%08X. Those 4 bytes, read as a float, are %.1f." : "O primeiro sinal é 0x%08X. Esses 4 bytes, lidos como float, são %.1f.",
             (unsigned)in->v[1], (double)f);
}

/* --- carta ------------------------------------------------------------------- */

#define DASHES "---------------------"

static void letter(const MissionInput *in, int length, int letters, char *out, size_t size)
{
    char text[MISSION_INPUTS] = {0};
    for (int i = 0; i < letters; i++) {
        text[i] = (char)in->v[1 + i];
    }
    snprintf(out, size, "[%s]\n %.*s\n", text, length, DASHES);
}

OUTPUT(carta_counts_end) { letter(in, (int)in->v[0] + 1, (int)in->v[0], out, size); }
OUTPUT(carta_short) { letter(in, (int)in->v[0], (int)in->v[0] - 1, out, size); }
OUTPUT(carta_marked)
{
    char marks[MISSION_INPUTS] = {0};
    memset(marks, '?', (size_t)in->v[0]);
    snprintf(out, size, "[%s]\n %.*s\n", marks, (int)in->v[0], DASHES);
}

static const Slip carta_slips[] = {
    {carta_counts_end,
     {"O 0 do fim é uma letra da carta?",
      "Is the 0 at the end a letter of the letter?"},
     {"O bloco precisa de n + 1 bytes, mas o tamanho da carta é n: o 0 só marca onde ela acaba.",
      "The block needs n + 1 bytes, but the length of the letter is n: the 0 only marks where it ends."}},
    {carta_short,
     {"A última letra foi copiada?",
      "Was the last letter copied?"},
     {"O texto perdeu a última letra. A cópia vai de 0 a n - 1, e o 0 fica na casa n.",
      "The text lost its last letter. The copy goes from 0 to n - 1, and the 0 goes in cell n."}},
    {carta_marked,
     {"A carta guarda o texto ou só o endereço dele?",
      "Does the letter keep the text or only its address?"},
     {"Quem chamou riscou s depois, e a carta mudou junto. Copie as letras para dentro do bloco.",
      "The caller scratched s afterwards, and the letter changed along. Copy the letters into the block."}},
};

static void carta_explain(const MissionInput *in, char *out, size_t size)
{
    const int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "The struct has 4 bytes, the text %d and the 0 at the end 1: ask malloc for %d."
                                       : "A struct tem 4 bytes, o texto %d e o 0 do fim 1: peça %d ao malloc.", n, 4 + n + 1);
}

/* --- the texts --------------------------------------------------------------- */

const Teaching layout_teachings[LAYOUT_TEACHINGS] = {
    {"carga",
     {"Numa struct os campos ficam um depois do outro; numa union, todos começam no mesmo byte, e só o último gravado "
      "vale. A union não lembra qual foi. Por isso anda com uma etiqueta: um enum que diz o que há dentro.",
      "In a struct the fields come one after the other; in a union they all start at the same byte, and only the last "
      "one written counts. The union does not remember which. So it travels with a label: an enum that says what is "
      "inside."},
     {"Cada leitura olha a etiqueta e abre só o campo que foi gravado. A carga inteira custa a etiqueta mais o maior dos "
      "campos, e não a soma dos três.",
      "Each reading looks at the label and opens only the field that was written. The whole cargo costs the label plus "
      "the largest field, not the sum of the three."},
     {"switch (c->tipo) com um case para cada etiqueta: quando nascer um quarto tipo, o compilador de verdade, com "
      "-Wall, avisa do case que falta.",
      "switch (c->tipo) with a case for each label: when a fourth kind is born, a real compiler, with -Wall, warns about "
      "the missing case."},
     SLIPS(carga_slips), carga_explain, false},
    {"termometro",
     {"25.0 e 1103626240 são os mesmos 32 bits, lidos de dois jeitos. Mas o C tem a regra de strict aliasing: um valor "
      "só pode ser lido pelo seu tipo, ou byte a byte. Quem converte o ponteiro mente ao compilador.",
      "25.0 and 1103626240 are the same 32 bits, read in two ways. But C has the strict aliasing rule: a value may only "
      "be read through its own type, or byte by byte. Whoever converts the pointer lies to the compiler."},
     {"memcpy copia bytes, e bytes podem ver tudo. Depois da cópia, f é um float de verdade. Com -O2, o compilador troca "
      "o memcpy por uma instrução só: a forma certa também é a rápida.",
      "memcpy copies bytes, and bytes may see everything. After the copy, f is a true float. With -O2, the compiler "
      "turns the memcpy into a single instruction: the right way is also the fast one."},
     {"Uma union { unsigned bits; float f; } também vale em C: grave em bits e leia f. Em C++ essa leitura é indefinida, "
      "e só o memcpy serve nos dois.",
      "A union { unsigned bits; float f; } is also valid in C: write to bits and read f. In C++ that reading is "
      "undefined, and only memcpy works in both."},
     SLIPS(termometro_slips), termometro_explain, false},
    {"carta",
     {"Um vetor sem tamanho no fim da struct não ocupa nada: só dá nome aos bytes que vêm depois dela. Quem decide "
      "quantos são é o malloc. A ficha e o conteúdo ficam juntos, num bloco só.",
      "An array with no size at the end of a struct takes no room: it only names the bytes that come after it. malloc "
      "decides how many there are. The record and its contents stay together, in a single block."},
     {"O bloco tem a struct, as n letras e o 0 do fim. texto começa logo depois de tamanho, então não há segundo "
      "ponteiro para guardar, seguir ou liberar.",
      "The block holds the struct, the n letters and the 0 at the end. texto starts right after tamanho, so there is no "
      "second pointer to keep, follow or free."},
     {"Com char *texto na struct seriam dois malloc e dois free. Vale a pena quando o texto muda de tamanho sem mudar a "
      "ficha de lugar.",
      "With char *texto in the struct there would be two mallocs and two frees. It is worth it when the text changes "
      "size without moving the record."},
     SLIPS(carta_slips), carta_explain, false},
};
