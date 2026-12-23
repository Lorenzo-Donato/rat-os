/* Slips and texts of acts 3 and 4: functions, files and arrays. */
#include <stdio.h>
#include <string.h>

#include "core/teaching_lists.h"
#include "core/teaching_parts.h"

/* --- limita ------------------------------------------------------------------- */

static void number(int v, char *out, size_t size) { snprintf(out, size, "%d\n", v); }

OUTPUT(limita_starter) { number(in->v[0] < in->v[1] ? in->v[1] : in->v[2], out, size); }
OUTPUT(limita_no_min) { number(in->v[0] > in->v[2] ? in->v[2] : in->v[0], out, size); }
OUTPUT(limita_no_max) { number(in->v[0] < in->v[1] ? in->v[1] : in->v[0], out, size); }
OUTPUT(limita_same) { number(in->v[0], out, size); }
OUTPUT(limita_swapped) { number(in->v[0] < in->v[1] ? in->v[2] : in->v[0] > in->v[2] ? in->v[1] : in->v[0], out, size); }

static const Slip limita_slips[] = {
    {limita_starter,
     {"O que a função devolve quando o valor já está no meio?", "What does the function return when the value is already in the middle?"},
     {"Quem não está abaixo de min recebe max, mesmo estando no meio. Pergunte antes se passou de max; se não, devolva o valor.",
      "Whatever is not below min gets max, even in the middle. Ask first if it is above max; if not, return the value."}},
    {limita_no_min,
     {"O que acontece com um valor abaixo de min?", "What happens to a value below min?"},
     {"O limite de cima funciona; o de baixo não existe ainda.", "The upper limit works; the lower one does not exist yet."}},
    {limita_no_max,
     {"O que acontece com um valor acima de max?", "What happens to a value above max?"},
     {"O limite de baixo funciona; o de cima não existe ainda.", "The lower limit works; the upper one does not exist yet."}},
    {limita_same,
     {"Em que caso a resposta é diferente do valor?", "In which case is the answer different from the value?"},
     {"A função devolve o valor sem prender. Faltam as duas perguntas.", "The function returns the value unheld. Both questions are missing."}},
    {limita_swapped,
     {"Se passou de max, qual limite segura?", "If it went above max, which limit holds it?"},
     {"Os limites estão trocados: abaixo de min devolve min, acima de max devolve max.",
      "The limits are swapped: below min returns min, above max returns max."}},
};

static void limita_explain(const MissionInput *in, char *out, size_t size)
{
    int v = (int)in->v[0], lo = (int)in->v[1], hi = (int)in->v[2];
    if (v < lo) {
        snprintf(out, size, tell_english() ? "%d is below %d: the answer is %d." : "%d fica abaixo de %d: a resposta é %d.", v, lo, lo);
    } else if (v > hi) {
        snprintf(out, size, tell_english() ? "%d is above %d: the answer is %d." : "%d passa de %d: a resposta é %d.", v, hi, hi);
    } else {
        snprintf(out, size, tell_english() ? "%d is already between %d and %d: it does not change." : "%d já está entre %d e %d: não muda.", v, lo, hi);
    }
}

/* --- salas -------------------------------------------------------------------- */

static void salas_print(int hot, const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "Salas quentes: %d de %d\n", hot, in->count - 1);
}

OUTPUT(salas_zero) { salas_print(0, in, out, size); }
OUTPUT(salas_equal) { salas_print(count_above(LIST(in), 29), in, out, size); }
OUTPUT(salas_short) { salas_print(in->count > 2 ? count_above(in->v + 1, in->count - 2, 30) : 0, in, out, size); }
OUTPUT(salas_last) { salas_print(in->v[in->count - 1] > 30, in, out, size); }

static const Slip salas_slips[] = {
    {salas_zero,
     {"Quem chama temperatura()? Quantas vezes?", "Who calls temperatura()? How many times?"},
     {"O contador ficou em 0. Para cada sala, chame temperatura() uma vez e compare com 30.",
      "The counter stayed at 0. For each room, call temperatura() once and compare with 30."}},
    {salas_equal,
     {"30 passa de 30?", "Is 30 above 30?"},
     {"A sala com exatos 30 foi contada. \"Passar de 30\" é >.", "The room at exactly 30 was counted. \"Above 30\" is >."}},
    {salas_short,
     {"Quantas voltas o laço deu?", "How many turns did the loop take?"},
     {"A última sala ficou de fora: o laço precisa de n voltas.", "The last room was left out: the loop needs n turns."}},
    {salas_last,
     {"O contador sobrevive de uma volta para a outra?", "Does the counter survive from one turn to the next?"},
     {"Só a última sala contou: o contador recomeça a cada volta, ou usa = no lugar de ++.",
      "Only the last room counted: the counter starts again on each turn, or uses = instead of ++."}},
};

static void salas_explain(const MissionInput *in, char *out, size_t size)
{
    int n = in->count - 1;
    int hot = count_above(LIST(in), 30);
    snprintf(out, size, tell_english() ? "%d rooms: " : "%d salas: ", n);
    tell_values(out, size, LIST(in));
    tell_int(out, size, tell_english() ? ". Above 30 there are " : ". Passam de 30: ", hot);
    tell_text(out, size, ".");
}

/* --- mdc ---------------------------------------------------------------------- */

OUTPUT(mdc_one) { number(in->v[1] == 0 ? in->v[0] : 1, out, size); }
OUTPUT(mdc_smaller) { number(in->v[1] == 0 || in->v[0] < in->v[1] ? in->v[0] : in->v[1], out, size); }
OUTPUT(mdc_rest) { number(in->v[1] == 0 ? in->v[0] : in->v[0] % in->v[1], out, size); }
OUTPUT(mdc_b) { number(in->v[1], out, size); }

static const Slip mdc_slips[] = {
    {mdc_one,
     {"1 divide tudo. Mas é o maior que divide os dois?", "1 divides everything. But is it the largest that divides both?"},
     {"Só o caso b == 0 está pronto. Nos outros, a resposta é a mesma do par (b, a % b), que é menor.",
      "Only the case b == 0 is done. In the others, the answer is the same as for the pair (b, a % b), which is smaller."}},
    {mdc_smaller,
     {"O menor dos dois sempre divide o outro?", "Does the smaller of the two always divide the other?"},
     {"Você devolve o menor número, que nem sempre divide o maior. Continue com o par (b, a % b) até b chegar a 0.",
      "You return the smaller number, which does not always divide the other. Go on with the pair (b, a % b) until b reaches 0."}},
    {mdc_rest,
     {"Um resto só basta?", "Is a single remainder enough?"},
     {"Você parou no primeiro resto. O processo se repete: o par vira (b, resto) até o resto ser 0.",
      "You stopped at the first remainder. The process repeats: the pair becomes (b, remainder) until the remainder is 0."}},
    {mdc_b,
     {"Quando b chega a 0, quem guarda a resposta?", "When b reaches 0, who holds the answer?"},
     {"Voltou o b. Quando b é 0, a resposta está em a.", "b came back. When b is 0, the answer is in a."}},
};

static void mdc_explain(const MissionInput *in, char *out, size_t size)
{
    int a = (int)in->v[0], b = (int)in->v[1];
    out[0] = 0;
    for (int i = 0; i < 12; i++) {
        size_t used = strlen(out);
        snprintf(out + used, size - used, "%s(%d, %d)", i > 0 ? " → " : "", a, b);
        if (b == 0) {
            break;
        }
        int rest = a % b;
        a = b;
        b = rest;
    }
    tell_int(out, size, tell_english() ? ". With b at 0, the answer is " : ". Com b em 0, a resposta é ", a);
    tell_text(out, size, ".");
}

/* --- inverter ----------------------------------------------------------------- */

OUTPUT(inverter_same) { tell_spaced(LIST(in), out, size); }

void reversed(const int32_t *v, int n, int32_t *out)
{
    for (int i = 0; i < n; i++) {
        out[i] = v[n - 1 - i];
    }
}

OUTPUT(inverter_short)
{
    int32_t back[MISSION_INPUTS];
    reversed(in->v + 1, in->count - 1, back);
    tell_spaced(back, in->count - 2, out, size);
}

static const Slip inverter_slips[] = {
    {inverter_same,
     {"Por qual índice o segundo laço começa?", "At which index does the second loop start?"},
     {"Saiu na ordem de entrada. O laço que mostra precisa começar no último, n - 1, e descer.",
      "It came out in the order it came in. The loop that prints must start at the last, n - 1, and go down."}},
    {inverter_short,
     {"O laço chega ao índice 0?", "Does the loop reach index 0?"},
     {"Faltou o primeiro valor: i > 0 para antes do índice 0. Use i >= 0.", "The first value is missing: i > 0 stops before index 0. Use i >= 0."}},
};

static void inverter_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t back[MISSION_INPUTS];
    int n = in->count - 1;
    reversed(in->v + 1, n, back);
    snprintf(out, size, tell_english() ? "%d values, in v[0] to v[%d]. Last to first: " : "%d valores, de v[0] a v[%d]. Do último ao primeiro: ", n, n - 1);
    tell_values(out, size, back, n);
    tell_text(out, size, ".");
}

/* --- ordenar ------------------------------------------------------------------ */

static void sorted(const MissionInput *in, int passes, int sign, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    int n = in->count - 1;
    memcpy(v, in->v + 1, sizeof v[0] * (size_t)n);
    sort_passes(v, n, passes, sign);
    tell_spaced(v, n, out, size);
}

OUTPUT(ordenar_one_pass) { sorted(in, 1, 1, out, size); }
OUTPUT(ordenar_two_passes) { sorted(in, 2, 1, out, size); }
OUTPUT(ordenar_down) { sorted(in, MISSION_INPUTS, -1, out, size); }

static const Slip ordenar_slips[] = {
    {ordenar_one_pass,
     {"Depois de uma passada, qual valor já está no lugar certo? E os outros?", "After one pass, which value is already in place? And the others?"},
     {"Uma passada leva só o maior para o fim. Com n valores, são até n - 1 passadas: ponha o laço dentro de outro.",
      "One pass only takes the largest to the end. With n values it takes up to n - 1 passes: put the loop inside another."}},
    {ordenar_two_passes,
     {"Quantas passadas uma lista ao contrário precisa?", "How many passes does a reversed list need?"},
     {"Duas passadas só garantem os dois maiores. O número de passadas depende de n.", "Two passes only settle the two largest. The number of passes depends on n."}},
    {ordenar_down,
     {"A troca acontece quando o vizinho da direita é maior ou menor?", "Does the swap happen when the right neighbor is larger or smaller?"},
     {"Saiu do maior para o menor: a comparação está virada.", "It came out from largest to smallest: the comparison is reversed."}},
    {inverter_same,
     {"Alguma troca chegou a acontecer?", "Did any swap happen?"},
     {"A lista saiu como entrou. A troca precisa de uma variável à parte para não perder um dos valores.",
      "The list came out as it came in. A swap needs an extra variable so that no value is lost."}},
};

static void ordenar_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    int n = in->count - 1;
    memcpy(v, in->v + 1, sizeof v[0] * (size_t)n);
    sort_passes(v, n, 1, 1);
    snprintf(out, size, "%s", tell_english() ? "After one pass: " : "Depois de uma passada: ");
    tell_values(out, size, v, n);
    sort_passes(v, n, n, 1);
    tell_text(out, size, tell_english() ? ". In order: " : ". Em ordem: ");
    tell_values(out, size, v, n);
    tell_text(out, size, ".");
}

const Teaching function_teachings[FUNCTION_TEACHINGS] = {
    {"limita",
     {"Uma função recebe valores e devolve um. return termina na hora: depois de um if com return, o resto só roda se a resposta foi não. São três casos: abaixo, acima e no meio.",
      "A function takes values and returns one. return ends it at once: after an if with return, the rest only runs if the answer was no. There are three cases: below, above and in the middle."},
     {"Cada return cuida de um caso e tira esse caso do caminho. Na última linha só chega quem está entre min e max, então basta devolver o valor. Reparo respeita o máximo. Só o reforço passa dele.",
      "Each return handles one case and takes it out of the way. Only what is between min and max reaches the last line, so returning the value is enough. Repair respects the cap. Only reinforcement exceeds it."},
     {"Numa linha: return v < min ? min : v > max ? max : v; ou prender em duas etapas, primeiro por cima, depois por baixo.",
      "In one line: return v < min ? min : v > max ? max : v; or hold it in two steps, first from above, then from below."},
     SLIPS(limita_slips), limita_explain, false},
    {"salas",
     {"O .h diz que funções existem; o .c diz o que fazem. Com #include \"sensores.h\" você pode chamá-las sem ver o código. temperatura() entrega a próxima sala a cada chamada.",
      "The .h says which functions exist; the .c says what they do. With #include \"sensores.h\" you can call them without seeing the code. temperatura() gives the next room on each call."},
     {"Você chamou temperatura() uma vez por sala, e o contador conta só as salas já visitadas. O módulo cuida de onde os dados vêm; seu código, do que fazer com eles.",
      "You called temperatura() once per room, and the counter counts only the rooms already visited. The module handles where data comes from; your code, what to do with it."},
     {"Recursão: conta(n) é a sala de agora mais conta(n - 1). Sem laço, e o caso n == 0 faz o papel do começo em 0.",
      "Recursion: conta(n) is the current room plus conta(n - 1). No loop, and the case n == 0 plays the part of starting at 0."},
     SLIPS(salas_slips), salas_explain, false},
    {"mdc",
     {"Troque um problema por outro menor com a mesma resposta. Quem divide a e b também divide b e a % b. O par encolhe a cada volta, e com b em 0 a resposta é a.",
      "Trade a problem for a smaller one with the same answer. What divides a and b also divides b and a % b. The pair shrinks on each turn, and with b at 0 the answer is a."},
     {"Invariante: o mdc do par nunca muda. E termina, porque o resto é sempre menor que b: ele desce até 0. Aí a é divisor dele mesmo e de 0.",
      "Invariant: the pair's divisor never changes. And it ends, because the remainder is always smaller than b: it goes down to 0. Then a divides itself and 0."},
     {"Por recursão: if (b == 0) return a; return mdc(b, a % b); — traduz direto a regra de Euclides sem laço nem variável auxiliar.",
      "With recursion: if (b == 0) return a; return mdc(b, a % b); — translates Euclid's rule directly with no loop or helper variable."},
     SLIPS(mdc_slips), mdc_explain, false},
    {"inverter",
     {"Um vetor guarda vários valores numa fila de casas numeradas a partir de 0. Com n valores, a última casa é n - 1: v[n] já não é sua. Primeiro guarde todos, depois ande de trás para frente.",
      "An array keeps many values in a row of cells numbered from 0. With n values, the last cell is n - 1: v[n] is no longer yours. Keep them all first, then walk backwards."},
     {"O primeiro valor a sair é o último a entrar, então foi preciso guardar todos. Invariante do segundo laço: as casas depois de i já saíram; faltam de i até 0.",
      "The first value out is the last one in, so all had to be kept. Invariant of the second loop: the cells after i are already out; from i to 0 are left."},
     {"Trocar as pontas e ir para o meio, com i subindo e j descendo, inverte o próprio vetor. Ou recursão: leia, chame de novo, e só então mostre.",
      "Swapping the ends towards the middle, with i going up and j down, reverses the array itself. Or recursion: read, call again, and only then print."},
     SLIPS(inverter_slips), inverter_explain, true},
    {"ordenar",
     {"Comparar vizinhos e trocar os errados leva o maior para o fim, e só ele. Repita: cada passada acerta mais um. Para trocar, guarde um dos valores à parte.",
      "Comparing neighbors and swapping the wrong ones takes the largest to the end, and only it. Repeat: each pass settles one more. To swap, keep one of the values aside."},
     {"Invariante: depois de k passadas, os k maiores estão no fim, em ordem. Com n - 1 passadas não sobra ninguém fora do lugar.",
      "Invariant: after k passes, the k largest are at the end, in order. With n - 1 passes nobody is left out of place."},
     {"Inserção: pegue cada valor e empurre os maiores até achar o lugar dele. Numa lista quase pronta, ela quase não trabalha.",
      "Insertion: take each value and push the larger ones until its place is found. On a list almost in order, it hardly works at all."},
     SLIPS(ordenar_slips), ordenar_explain, true},
};
