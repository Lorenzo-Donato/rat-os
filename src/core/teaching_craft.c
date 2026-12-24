/* Slips and texts of campaign_craft.c: the exit code, functions, arrays
 * changed by functions, and rows on the heap. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "core/teaching_parts.h"

/* --- saida -------------------------------------------------------------------- */

static void ended(bool failed, int code, char *out, size_t size)
{
    snprintf(out, size, "%s\n" MISSION_EXIT_LINE, failed ? "falha" : "ok", code);
}

OUTPUT(saida_always_zero) { ended(in->v[0] > 90, 0, out, size); }
OUTPUT(saida_always_one) { ended(in->v[0] > 90, 1, out, size); }
OUTPUT(saida_swapped) { ended(in->v[0] > 90, in->v[0] <= 90, out, size); }
OUTPUT(saida_at_90) { ended(in->v[0] >= 90, in->v[0] >= 90, out, size); }

static const Slip saida_slips[] = {
    {saida_always_zero,
     {"Quando a caldeira falha, qual return roda?", "When the boiler fails, which return runs?"},
     {"O texto diz falha, mas a main devolveu 0, que quer dizer sucesso. Ponha return 1; dentro do if.",
      "The text says falha, but main returned 0, which means success. Put return 1; inside the if."}},
    {saida_always_one,
     {"E quando dá tudo certo, o que a main devolve?", "And when all goes well, what does main return?"},
     {"A main devolveu 1 até com a pressão boa. Quem mostra \"ok\" termina com return 0;.",
      "main returned 1 even with a good pressure. Whoever prints \"ok\" ends with return 0;."}},
    {saida_swapped,
     {"Para o terminal, 0 é sim ou é não?", "To the terminal, is 0 a yes or a no?"},
     {"Os números estão trocados. Na main é ao contrário do if: 0 é sucesso, e qualquer outro é um erro.",
      "The numbers are swapped. In main it is the reverse of an if: 0 is success, and any other is an error."}},
    {saida_at_90,
     {"90 está acima de 90?", "Is 90 above 90?"},
     {"A pressão de 90 ainda é boa. \"Acima de 90\" é > 90, sem o igual.", "A pressure of 90 is still good. \"Above 90\" is > 90, without the equal."}},
};

static void saida_explain(const MissionInput *in, char *out, size_t size)
{
    int v = (int)in->v[0];
    if (v > 90) {
        snprintf(out, size, tell_english() ? "%d is above 90: it prints \"falha\" and main returns 1." : "%d passa de 90: mostra \"falha\" e a main devolve 1.", v);
    } else {
        snprintf(out, size, tell_english() ? "%d is not above 90: it prints \"ok\" and main returns 0." : "%d não passa de 90: mostra \"ok\" e a main devolve 0.", v);
    }
}

/* --- area --------------------------------------------------------------------- */

OUTPUT(area_printed) { snprintf(out, size, "%d\nArea: 0\n", (int)(in->v[0] * in->v[1])); }
OUTPUT(area_zero) { (void)in; snprintf(out, size, "Area: 0\n"); }
OUTPUT(area_sum) { snprintf(out, size, "Area: %d\n", (int)(in->v[0] + in->v[1])); }
OUTPUT(area_edge) { snprintf(out, size, "Area: %d\n", (int)(2 * (in->v[0] + in->v[1]))); }
OUTPUT(area_twice)
{
    int a = (int)(in->v[0] * in->v[1]);
    snprintf(out, size, "%d\nArea: %d\n", a, a);
}

static const Slip area_slips[] = {
    {area_printed,
     {"Que número a main recebeu de volta?", "Which number did main get back?"},
     {"A função mostrou o total, mas devolveu 0, e a main só conhece o que volta pelo return. Devolva total.",
      "The function printed the total but returned 0, and main only knows what comes back through return. Return total."}},
    {area_zero,
     {"O que está escrito depois do return?", "What is written after return?"},
     {"A conta foi feita e jogada fora: a função devolve 0. Devolva o total.", "The sum was done and thrown away: the function returns 0. Return the total."}},
    {area_sum,
     {"Uma sala de 3 por 4 tem quantos azulejos?", "How many tiles does a 3 by 4 room have?"},
     {"Você somou os lados. São altura fileiras de largura azulejos: multiplique.", "You added the sides. There are height rows of width tiles: multiply."}},
    {area_edge,
     {"A pergunta é pela borda ou pelo chão?", "Is the question about the edge or the floor?"},
     {"Isso é o perímetro, a volta da sala. A área é largura * altura.", "That is the perimeter, the way around the room. The area is width * height."}},
    {area_twice,
     {"Quem deve mostrar o resultado?", "Who should print the result?"},
     {"O valor voltou certo, mas a função também o mostrou. Tire o printf dela: quem chama decide o que fazer com o valor.",
      "The value came back right, but the function printed it too. Take the printf out: the caller decides what to do with it."}},
};

static void area_explain(const MissionInput *in, char *out, size_t size)
{
    int w = (int)in->v[0], h = (int)in->v[1];
    snprintf(out, size, tell_english() ? "The call area(%d, %d) is worth %d * %d = %d." : "A chamada area(%d, %d) vale %d * %d = %d.", w, h, w, h, w * h);
}

/* --- senha -------------------------------------------------------------------- */

static void tickets(int n, int first, int step, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    for (int i = 0; i < n; i++) {
        v[i] = first + i * step;
    }
    case_print(v, n, out, size);
}

OUTPUT(senha_same) { tickets((int)in->v[0], 1, 0, out, size); }
OUTPUT(senha_from_zero) { tickets((int)in->v[0], 0, 1, out, size); }
OUTPUT(senha_zeros) { tickets((int)in->v[0], 0, 0, out, size); }

static const Slip senha_slips[] = {
    {senha_same,
     {"Quanto vale numero quando a função começa pela segunda vez?", "What is number worth when the function starts for the second time?"},
     {"Toda chamada começa do 0. Com static na frente do int, a variável não morre no return.",
      "Every call starts from 0. With static before the int, the variable does not die at the return."}},
    {senha_from_zero,
     {"O valor aumenta antes ou depois do return?", "Does the value grow before or after the return?"},
     {"A contagem funciona, mas a primeira senha saiu 0. Some 1 antes de devolver, ou comece em 1.",
      "The count works, but the first ticket was 0. Add 1 before returning, or start at 1."}},
    {senha_zeros,
     {"Quem soma 1 ao número?", "Who adds 1 to the number?"},
     {"O número nunca muda: falta somar 1 antes do return.", "The number never changes: adding 1 before the return is missing."}},
};

static void senha_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "%d call(s) to the same function: the tickets go from 1 to %d." : "%d chamada(s) da mesma função: as senhas vão de 1 a %d.", n, n);
}

/* --- esteira ------------------------------------------------------------------ */

OUTPUT(esteira_smeared)
{
    int32_t v[MISSION_INPUTS];
    for (int i = 0; i < in->v[0]; i++) {
        v[i] = in->v[1];
    }
    case_print(v, (int)in->v[0], out, size);
}

OUTPUT(esteira_lost)
{
    int32_t v[MISSION_INPUTS];
    for (int i = 0; i < in->v[0]; i++) {
        v[i] = in->v[i > 0 ? i : 1];
    }
    case_print(v, (int)in->v[0], out, size);
}

OUTPUT(esteira_left)
{
    int32_t v[MISSION_INPUTS];
    int n = (int)in->v[0];
    for (int i = 0; i < n; i++) {
        v[i] = in->v[1 + (i + 1) % n];
    }
    case_print(v, n, out, size);
}

OUTPUT(esteira_same) { case_print(LIST(in), out, size); }

static const Slip esteira_slips[] = {
    {esteira_smeared,
     {"Quando v[2] recebe v[1], o que v[1] já virou?", "When v[2] receives v[1], what has v[1] become?"},
     {"O primeiro valor apagou todos: cada cópia leu uma casa já trocada. Ande de trás para frente.",
      "The first value erased them all: each copy read a cell already changed. Walk backwards."}},
    {esteira_lost,
     {"Onde foi parar o último valor?", "Where did the last value go?"},
     {"As caixas andaram, mas a última se perdeu. Guarde v[n - 1] antes do laço e ponha em v[0] depois.",
      "The boxes moved, but the last one was lost. Keep v[n - 1] before the loop and put it in v[0] after."}},
    {esteira_left,
     {"Para que lado a esteira anda?", "Which way does the belt move?"},
     {"Ela girou para a esquerda. O pedido é para a direita: a última caixa vai para o começo.",
      "It turned to the left. The request is to the right: the last box goes to the start."}},
    {esteira_same,
     {"Alguma casa de v foi gravada?", "Was any cell of v written?"},
     {"O vetor saiu igual. A função precisa gravar nas casas de v, não só em variáveis dela.",
      "The array came out the same. The function must write to the cells of v, not only to its own variables."}},
};

static void esteira_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "Of %d box(es), the last, %d, goes to v[0]. The others go from v[i - 1] to v[i]."
                                       : "Das %d caixa(s), a última, %d, vai para v[0]. As outras passam de v[i - 1] para v[i].",
             n, (int)in->v[n]);
}

/* --- transposta --------------------------------------------------------------- */

OUTPUT(transposta_same)
{
    int w = (int)in->v[1];
    out[0] = 0;
    for (int y = 0; y < in->v[0]; y++) {
        size_t used = strlen(out);
        case_print(in->v + 2 + y * w, w, out + used, size - used);
    }
}

OUTPUT(transposta_turned)
{
    int h = (int)in->v[0];
    int w = (int)in->v[1];
    out[0] = 0;
    for (int x = 0; x < w; x++) {
        int32_t line[4];
        for (int y = 0; y < h; y++) {
            line[y] = in->v[2 + (h - 1 - y) * w + x];
        }
        size_t used = strlen(out);
        case_print(line, h, out + used, size - used);
    }
}

static const Slip transposta_slips[] = {
    {transposta_same,
     {"Qual índice muda mais rápido: o da linha ou o da coluna?", "Which index changes faster: the row's or the column's?"},
     {"A matriz saiu como entrou. Para deitá-la, o laço de fora anda por x e o de dentro por y.",
      "The matrix came out as it came in. To lay it on its side, the outer loop walks x and the inner one y."}},
    {transposta_turned,
     {"Na primeira linha, quem vem primeiro: m[0][0] ou a de baixo?", "On the first line, who comes first: m[0][0] or the one below?"},
     {"Você girou a matriz um quarto de volta. Aqui a linha 0 continua sendo a primeira: y sobe de 0 até h - 1.",
      "You turned the matrix a quarter turn. Here row 0 still comes first: y goes up from 0 to h - 1."}},
};

static void transposta_explain(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    snprintf(out, size, tell_english() ? "It came in with %d row(s) of %d and goes out with %d row(s) of %d. The first one is column 0."
                                       : "Entrou com %d linha(s) de %d e sai com %d linha(s) de %d. A primeira é a coluna 0.",
             h, w, w, h);
}

/* --- linhas ------------------------------------------------------------------- */

OUTPUT(linhas_shared)
{
    int h = (int)in->v[0];
    int w = (int)in->v[1];
    out[0] = 0;
    for (int y = 0; y < h; y++) {
        int32_t line[5];
        for (int x = 0; x < w; x++) {
            line[x] = (h - 1) * w + x;
        }
        size_t used = strlen(out);
        case_print(line, w, out + used, size - used);
    }
}

static const Slip linhas_slips[] = {
    {linhas_shared,
     {"Quantos blocos de w inteiros existem? E quantas linhas?", "How many blocks of w ints are there? And how many rows?"},
     {"Todas as linhas apontam para o mesmo bloco, e a última gravação vale para todas. O malloc da linha vai dentro do laço.",
      "All the rows point to the same block, and the last write holds for all. The row's malloc goes inside the loop."}},
};

static void linhas_explain(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    snprintf(out, size, tell_english() ? "%d row(s) of %d: 1 block of pointers and %d of ints. That is %d malloc and %d free."
                                       : "%d linha(s) de %d: 1 bloco de ponteiros e %d de inteiros. São %d malloc e %d free.",
             h, w, h, h + 1, h + 1);
}

/* --- pascal ------------------------------------------------------------------- */

OUTPUT(pascal_ones)
{
    out[0] = 0;
    for (int i = 0; i < in->v[0]; i++) {
        for (int j = 0; j <= i; j++) {
            tell_text(out, size, "1 ");
        }
        tell_text(out, size, "\n");
    }
}

OUTPUT(pascal_short)
{
    MissionInput less = {{in->v[0] - 1}, 1};
    mission_at(mission_find("pascal"))->expect(&less, out, size);
}

static const Slip pascal_slips[] = {
    {pascal_ones,
     {"Quem está acima do número do meio?", "Who is above the number in the middle?"},
     {"Só as pontas estão certas. No meio, some t[i - 1][j - 1] com t[i - 1][j].", "Only the ends are right. In the middle, add t[i - 1][j - 1] and t[i - 1][j]."}},
    {pascal_short,
     {"Para n = 1, quantas linhas saem?", "For n = 1, how many rows come out?"},
     {"Falta a última linha: o laço precisa de n voltas, com i < n.", "The last row is missing: the loop needs n turns, with i < n."}},
};

static void pascal_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "%d row(s), the last with %d number(s): %d ints in all, each row in its own block."
                                       : "%d linha(s), a última com %d número(s): %d inteiros ao todo, cada linha no seu bloco.",
             n, n, n * (n + 1) / 2);
}

const Teaching craft_teachings[CRAFT_TEACHINGS] = {
    {"saida",
     {"Uma função é um trecho com nome que alguém chama. Quem chama a main é o sistema, quando o programa começa. O int antes dela promete um número de volta: 0 quer dizer que deu certo; outro, que houve um erro.",
      "A function is a named piece of code that someone calls. The system calls main when the program starts. The int before it promises a number back: 0 means it went well; another, that there was an error."},
     {"return 0; é a resposta padrão porque só há um jeito de dar certo e muitos de dar errado: cada erro pode ter seu número. Scripts, make e testes leem esse número, e não o texto.",
      "return 0; is the usual answer because there is one way to go right and many to go wrong: each error can have its number. Scripts, make and tests read that number, not the text."},
     {"Guarde a resposta numa variável, int codigo = 0;, mude-a no if e termine com return codigo;. Sem return no fim, a main devolve 0 sozinha (só ela).",
      "Keep the answer in a variable, int code = 0;, change it in the if and end with return code;. With no return at the end, main returns 0 by itself (only main)."},
     SLIPS(saida_slips), saida_explain, false},
    {"area",
     {"int area(int largura, int altura) diz tudo: devolve um int, chama-se area e recebe dois int. Cada parâmetro é uma caixa que já nasce cheia com o valor da chamada. return entrega o resultado.",
      "int area(int width, int height) says it all: it returns an int, its name is area and it takes two ints. Each parameter is a box born with the call's value in it. return delivers the result."},
     {"A chamada vale o que o return devolveu, como um número escrito ali. Por isso area(3, 4) cabe num printf, numa soma ou num if. Quem só mostra na tela não pode ser usado em contas.",
      "The call is worth what return gave back, like a number written there. So area(3, 4) fits in a printf, a sum or an if. What only shows up on the screen cannot be used in a sum."},
     {"Sem variável: return largura * altura; Uma função curta com um bom nome já explica a conta.",
      "Without a variable: return width * height; A short function with a good name already explains the sum."},
     SLIPS(area_slips), area_explain, false},
    {"senha",
     {"Uma variável local nasce na chamada e morre no return. Com static, ela nasce uma vez só, antes da main, e guarda o valor entre as chamadas. O nome continua visível só dentro da função.",
      "A local variable is born at the call and dies at the return. With static, it is born only once, before main, and keeps its value between calls. The name is still seen only inside the function."},
     {"O = 0 roda uma vez, não a cada chamada. static mora com as globais, não na pilha: veja no F7 que ela continua lá depois do return, com o valor que a última chamada deixou.",
      "The = 0 runs once, not on every call. static lives with the globals, not on the stack: see in F7 that it is still there after the return, with the value the last call left."},
     {"Uma global também lembra, mas qualquer função pode mexer nela. O melhor de tudo costuma ser quem chama guardar o número e passar por parâmetro.",
      "A global remembers too, but any function can touch it. Best of all, usually, is for the caller to keep the number and pass it as a parameter."},
     SLIPS(senha_slips), senha_explain, false},
    {"esteira",
     {"Um int chega à função como cópia, mas um vetor não é copiado: v[] é o vetor de quem chamou. Gravar em v[i] muda o original, e por isso a função pode ser void. O tamanho não vem junto: passe n.",
      "An int reaches the function as a copy, but an array is not copied: v[] is the caller's array. Writing to v[i] changes the original, so the function can be void. The size does not come along: pass n."},
     {"De trás para frente, a casa gravada já foi copiada adiante: nada se perde. Só a última não tem para onde ir, e por isso foi guardada antes.",
      "Walking backwards, the cell being written was already copied ahead: nothing is lost. Only the last has nowhere to go, and that is why it was kept first."},
     {"Troque a primeira casa com cada uma das outras, da segunda à última. Depois da volta toda, o vetor girou.",
      "Swap the first cell with each of the others, from the second to the last. After the whole walk, the array has turned."},
     SLIPS(esteira_slips), esteira_explain, true},
    {"transposta",
     {"m[y][x] é linha y, coluna x. Com y no laço de fora, você percorre linha por linha; com x no de fora, coluna por coluna. A matriz não muda: muda a ordem da visita. Cada volta de fora termina com um \\n.",
      "m[y][x] is row y, column x. With y in the outer loop you visit row by row; with x in the outer one, column by column. The matrix does not change: the order of the visit does. Each outer turn ends with a \\n."},
     {"São as mesmas h * w visitas, em outra ordem. Os limites acompanham os índices: x sempre vai até w e y até h, esteja o laço dentro ou fora.",
      "They are the same h * w visits, in another order. The limits go with the indices: x always goes up to w and y up to h, whether the loop is inside or outside."},
     {"Guarde a transposta em outra matriz, t[x][y] = m[y][x], e depois mostre t do jeito comum, com w linhas de h.",
      "Keep the transposed one in another matrix, t[x][y] = m[y][x], and then print t the usual way, with w rows of h."},
     SLIPS(transposta_slips), transposta_explain, true},
    {"linhas",
     {"int **m aponta para um bloco de ponteiros, e cada um aponta para uma linha. Por isso são dois tipos de malloc: um com sizeof(int *) e um com sizeof(int) por linha. m[y][x] segue as duas setas.",
      "int **m points to a block of pointers, and each one points to a row. So there are two kinds of malloc: one with sizeof(int *) and one with sizeof(int) per row. m[y][x] follows both arrows."},
     {"Cada malloc tem o seu free, na ordem contrária: primeiro as linhas, depois o bloco de ponteiros. Com free(m) antes, ninguém mais saberia onde as linhas estão.",
      "Each malloc has its free, in the reverse order: first the rows, then the block of pointers. With free(m) first, nobody would know where the rows are."},
     {"Dois blocos bastam: um de ponteiros e um de h * w inteiros, com m[y] = dados + y * w. São só dois free, e as linhas ficam vizinhas.",
      "Two blocks are enough: one of pointers and one of h * w ints, with m[y] = data + y * w. Only two frees, and the rows are neighbors."},
     SLIPS(linhas_slips), linhas_explain, false},
    {"pascal",
     {"int t[10][10] gastaria 100 casas para um triângulo de 55. Com um malloc por linha, cada uma tem o tamanho que precisa: i + 1. A linha de cima já está pronta quando você calcula a de agora.",
      "int t[10][10] would spend 100 cells on a triangle of 55. With one malloc per row, each has the size it needs: i + 1. The row above is ready when you compute the current one."},
     {"Invariante: ao começar a linha i, todas as de cima estão certas. O teste das pontas também protege: sem ele, t[i - 1][i] leria uma casa que a linha de cima não tem.",
      "Invariant: when row i starts, all the ones above are right. The test for the ends also protects: without it, t[i - 1][i] would read a cell the row above does not have."},
     {"Uma linha só basta: um bloco de n inteiros, atualizado da direita para a esquerda com v[j] += v[j - 1].",
      "A single row is enough: one block of n ints, updated from right to left with v[j] += v[j - 1]."},
     SLIPS(pascal_slips), pascal_explain, true},
};
