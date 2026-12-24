/* Slips and texts of the drawings. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/teaching_parts.h"

/* --- escada ------------------------------------------------------------------- */

/* n lines; line i, from 0, has first + i * step stars. */
static void stairs(int n, char c, int first, int step, char *out, size_t size)
{
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        case_line(0, c, first + i * step, out, size);
    }
}

OUTPUT(escada_column) { stairs((int)in->v[0], '*', 1, 0, out, size); }
OUTPUT(escada_square) { stairs((int)in->v[0], '*', (int)in->v[0], 0, out, size); }
OUTPUT(escada_down) { stairs((int)in->v[0], '*', (int)in->v[0], -1, out, size); }
OUTPUT(escada_from_zero) { stairs((int)in->v[0], '*', 0, 1, out, size); }
OUTPUT(escada_joined)
{
    out[0] = 0;
    case_line(0, '*', (int)in->v[0] * ((int)in->v[0] + 1) / 2, out, size);
}

static const Slip escada_slips[] = {
    {escada_column,
     {"Quantos asteriscos a linha 3 precisa? Quem os conta?", "How many stars does line 3 need? Who counts them?"},
     {"Cada linha saiu com um só. Ponha o printf(\"*\") dentro de um segundo laço, que dá i voltas.",
      "Each line came out with a single one. Put printf(\"*\") inside a second loop that takes i turns."}},
    {escada_square,
     {"O laço de dentro vai até n ou até i?", "Does the inner loop go up to n or up to i?"},
     {"Saiu um quadrado: o laço de dentro dá n voltas em toda linha. Na linha i ele deve dar i.",
      "It came out a square: the inner loop takes n turns on every line. On line i it should take i."}},
    {escada_down,
     {"Qual linha deve ser a mais curta?", "Which line should be the shortest?"},
     {"A escada está de cabeça para baixo. O número de asteriscos precisa crescer com i.",
      "The staircase is upside down. The number of stars must grow with i."}},
    {escada_from_zero,
     {"Com i em 0, quantos asteriscos saem?", "With i at 0, how many stars come out?"},
     {"A primeira linha saiu vazia e a última ficou curta. Com i a partir de 0, a linha tem i + 1.",
      "The first line came out empty and the last one short. With i starting at 0, the line has i + 1."}},
    {escada_joined,
     {"O \\n está dentro do laço das linhas?", "Is the \\n inside the loop of the lines?"},
     {"Tudo saiu numa linha só. O \\n vem depois do laço de dentro, mas ainda dentro do de fora.",
      "Everything came out on one line. The \\n comes after the inner loop, but still inside the outer one."}},
};

static void escada_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "%d line(s). Line 1 has 1 star, and line %d has %d." : "%d linha(s). A linha 1 tem 1 asterisco, e a linha %d tem %d.", n, n, n);
}

/* --- piramide ----------------------------------------------------------------- */

OUTPUT(piramide_left) { stairs((int)in->v[0], '#', 1, 2, out, size); }

OUTPUT(piramide_narrow)
{
    int n = (int)in->v[0];
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        case_line(n - 1 - i, '#', i + 1, out, size);
    }
}

OUTPUT(piramide_down)
{
    int n = (int)in->v[0];
    out[0] = 0;
    for (int i = n - 1; i >= 0; i--) {
        case_line(n - 1 - i, '#', 2 * i + 1, out, size);
    }
}

OUTPUT(piramide_shifted)
{
    int n = (int)in->v[0];
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        case_line(n - i, '#', 2 * i + 1, out, size);
    }
}

static const Slip piramide_slips[] = {
    {piramide_left,
     {"O que há antes do primeiro # em cada linha?", "What is there before the first # on each line?"},
     {"As caixas estão certas, mas encostadas à esquerda. Antes delas, um laço mostra n - 1 - i espaços.",
      "The boxes are right, but pushed to the left. Before them, a loop prints n - 1 - i spaces."}},
    {piramide_narrow,
     {"De uma linha para a outra, quantas caixas entram?", "From one line to the next, how many boxes come in?"},
     {"Cada linha cresceu uma caixa. Para ficar centrada, cresce duas, uma de cada lado: 2 * i + 1.",
      "Each line grew by one box. To stay centered it grows by two, one on each side: 2 * i + 1."}},
    {piramide_down,
     {"Qual linha deve sair primeiro?", "Which line should come out first?"},
     {"A pirâmide está de ponta-cabeça. A linha de 1 caixa sai primeiro, com mais espaços antes.",
      "The pyramid is upside down. The line with 1 box comes first, with the most spaces before it."}},
    {piramide_shifted,
     {"Quantos espaços a última linha tem?", "How many spaces does the last line have?"},
     {"Sobra um espaço em toda linha. A última tem zero: n - 1 - i, e não n - i.",
      "Every line has one space too many. The last has zero: n - 1 - i, not n - i."}},
};

static void piramide_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "%d line(s). The top one: %d space(s) and 1 box. The last one: 0 spaces and %d box(es)."
                                       : "%d linha(s). A de cima: %d espaço(s) e 1 caixa. A última: 0 espaços e %d caixa(s).",
             n, n - 1, 2 * n - 1);
}

/* --- losango ------------------------------------------------------------------ */

/* Lines n - i spaces and 2i - 1 stars, up to top and then down from bottom. */
static void diamond(int n, int bottom, bool centered, char *out, size_t size)
{
    out[0] = 0;
    for (int i = 1; i <= n; i++) {
        case_line(centered ? n - i : 0, '*', 2 * i - 1, out, size);
    }
    for (int i = bottom; i >= 1; i--) {
        case_line(centered ? n - i : 0, '*', 2 * i - 1, out, size);
    }
}

OUTPUT(losango_top) { diamond((int)in->v[0], 0, true, out, size); }
OUTPUT(losango_twice) { diamond((int)in->v[0], (int)in->v[0], true, out, size); }
OUTPUT(losango_left) { diamond((int)in->v[0], (int)in->v[0] - 1, false, out, size); }

OUTPUT(losango_two_tops)
{
    int n = (int)in->v[0];
    out[0] = 0;
    for (int i = 0; i < 2 * n - 1; i++) {
        int k = i < n ? i + 1 : i - n + 1;
        case_line(n - k, '*', 2 * k - 1, out, size);
    }
}

static const Slip losango_slips[] = {
    {losango_top,
     {"Depois da linha mais larga, o que falta?", "After the widest line, what is missing?"},
     {"Só a metade de cima saiu. Falta outro laço, com i descendo de n - 1 até 1, e a mesma chamada.",
      "Only the upper half came out. Another loop is missing, with i going down from n - 1 to 1, and the same call."}},
    {losango_twice,
     {"Quantas vezes a linha mais larga aparece?", "How many times does the widest line appear?"},
     {"A linha do meio saiu duas vezes. A metade de baixo começa em n - 1, não em n.",
      "The middle line came out twice. The lower half starts at n - 1, not at n."}},
    {losango_left,
     {"O primeiro argumento de linha muda de linha para linha?", "Does the first argument of linha change from line to line?"},
     {"As larguras estão certas, mas sem os espaços da esquerda: o primeiro argumento é n - i.",
      "The widths are right, but without the spaces on the left: the first argument is n - i."}},
    {losango_two_tops,
     {"Na segunda metade, i sobe ou desce?", "In the second half, does i go up or down?"},
     {"A metade de baixo repete a de cima. Nela i precisa descer, de n - 1 até 1.",
      "The lower half repeats the upper one. There i must go down, from n - 1 to 1."}},
};

static void losango_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "%d line(s) going up, to %d star(s), and %d going down: %d in all."
                                       : "%d linha(s) subindo, até %d asterisco(s), e %d descendo: %d ao todo.",
             n, 2 * n - 1, n - 1, 2 * n - 1);
}

/* --- tela --------------------------------------------------------------------- */

OUTPUT(tela_no_edge) { case_canvas(in, false, false, true, out, size); }
OUTPUT(tela_rows_only) { case_canvas(in, true, false, true, out, size); }
OUTPUT(tela_columns_only) { case_canvas(in, false, true, true, out, size); }
OUTPUT(tela_no_rat) { case_canvas(in, true, true, false, out, size); }

static const Slip tela_slips[] = {
    {tela_no_edge,
     {"Que casas têm i == 0? E que outras também são borda?", "Which cells have i == 0? And which others are also on the edge?"},
     {"O chão e o rato estão certos, mas falta a borda: primeira e última linha, primeira e última coluna.",
      "The floor and the rat are right, but the edge is missing: first and last row, first and last column."}},
    {tela_rows_only,
     {"E a primeira casa de cada linha? E a última?", "What about the first cell of each row? And the last?"},
     {"Só as linhas de cima e de baixo têm #. Faltam as colunas j == 0 e j == w - 1.",
      "Only the top and bottom rows have #. The columns j == 0 and j == w - 1 are missing."}},
    {tela_columns_only,
     {"E a primeira linha inteira? E a última?", "What about the whole first row? And the last?"},
     {"Só as colunas da ponta têm #. Faltam as linhas i == 0 e i == h - 1.",
      "Only the outer columns have #. The rows i == 0 and i == h - 1 are missing."}},
    {tela_no_rat,
     {"Quem foi gravado por último na casa do rato?", "What was written last in the rat's cell?"},
     {"A sala está certa, mas o rato sumiu: grave o R depois do chão, senão o ponto o apaga.",
      "The room is right, but the rat is gone: write the R after the floor, or the dot erases it."}},
};

static void tela_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, tell_english() ? "%d rows of %d characters. The rat is at row %d, column %d, counting from 0."
                                       : "%d linhas de %d caracteres. O rato está na linha %d, coluna %d, contando de 0.",
             (int)in->v[0], (int)in->v[1], (int)in->v[2], (int)in->v[3]);
}

const Teaching pattern_teachings[PATTERN_TEACHINGS] = {
    {"escada",
     {"Um desenho é feito de linhas, e cada linha, de caracteres. O laço de fora anda pelas linhas; o de dentro repete o caractere. Pergunte sempre: na linha i, quantos? Aqui a resposta é i.",
      "A drawing is made of lines, and each line of characters. The outer loop walks over the lines; the inner one repeats the character. Always ask: on line i, how many? Here the answer is i."},
     {"O laço de dentro recomeça a cada linha e usa o i dela como limite. Ao todo são 1 + 2 + ... + n asteriscos: com o dobro de linhas, cerca de quatro vezes mais trabalho.",
      "The inner loop starts again on each line and uses its i as the limit. In all there are 1 + 2 + ... + n stars: with twice the lines, about four times the work."},
     {"Desça com i de n até 1 e a escada fica de cabeça para baixo. Mostre n - i espaços antes, e ela encosta na direita.",
      "Go down with i from n to 1 and the staircase turns upside down. Print n - i spaces first, and it leans on the right."},
     SLIPS(escada_slips), escada_explain, true},
    {"piramide",
     {"Centrar é contar os espaços também. Faça uma tabela com a linha, os espaços e as caixas: para n = 3, (0, 2, 1), (1, 1, 3), (2, 0, 5). Os espaços caem de 1 em 1 e as caixas sobem de 2 em 2.",
      "Centering means counting the spaces too. Make a table of line, spaces and boxes: for n = 3, (0, 2, 1), (1, 1, 3), (2, 0, 5). The spaces fall by 1 and the boxes rise by 2."},
     {"Você achou a fórmula na tabela: n - 1 - i espaços e 2 * i + 1 caixas. Quando um lado cai 1 e a largura sobe 2, o centro não sai do lugar.",
      "You found the formula in the table: n - 1 - i spaces and 2 * i + 1 boxes. When one side falls by 1 and the width rises by 2, the center stays put."},
     {"Um laço só para a linha toda: com j de 0 até n - 1 + i, mostre espaço se j < n - 1 - i, e # se não.",
      "A single loop for the whole line: with j from 0 to n - 1 + i, print a space if j < n - 1 - i, and # otherwise."},
     SLIPS(piramide_slips), piramide_explain, true},
    {"losango",
     {"Quando o mesmo trecho serve em dois lugares, ele vira função. linha(espacos, cheios) não sabe nada de losangos: recebe dois números e desenha uma linha. void quer dizer que ela faz algo e não devolve valor.",
      "When the same piece serves in two places, it becomes a function. linha(blanks, stars) knows nothing about diamonds: it takes two numbers and draws a line. void means it does something and returns no value."},
     {"As duas metades pensam só em i; quem sabe desenhar é a função. Um conserto em linha vale para o losango inteiro. É para isso que se divide um programa em funções.",
      "Both halves only think about i; the function is the one that can draw. A fix in linha holds for the whole diamond. That is what splitting a program into functions is for."},
     {"Um laço só, com i de 1 - n até n - 1: a distância do meio é i sem o sinal, e ela é o número de espaços.",
      "A single loop, with i from 1 - n to n - 1: the distance to the middle is i without its sign, and that is the number of spaces."},
     SLIPS(losango_slips), losango_explain, true},
    {"tela",
     {"printf só anda para a frente. Numa matriz de char você desenha em qualquer ordem, até por cima do que já fez, e mostra no fim. É assim que a tela deste terminal funciona. '.' com aspas simples é um caractere só.",
      "printf only moves forward. In a matrix of char you draw in any order, even over what is already there, and print at the end. This terminal's screen works that way. '.' in single quotes is one character."},
     {"Primeiro o fundo, depois a borda, e o rato por cima: cada gravação cobre a anterior. O laço que mostra não sabe o que é parede nem rato, só copia as casas.",
      "First the background, then the edge, and the rat on top: each write covers the one before. The loop that prints knows nothing of walls or rats, it only copies cells."},
     {"Deixe uma casa a mais por linha e guarde ali o '\\0'. Cada linha vira um texto, e printf(\"%s\\n\", tela[i]) a mostra inteira.",
      "Leave one extra cell per row and keep '\\0' in it. Each row becomes a text, and printf(\"%s\\n\", tela[i]) prints it whole."},
     SLIPS(tela_slips), tela_explain, true},
};
