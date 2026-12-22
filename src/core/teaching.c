#include "core/teaching_parts.h"

#include <stdio.h>
#include <string.h>

static int sum_of(const int32_t *v, int n)
{
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum += v[i];
    }
    return sum;
}

static int above(const int32_t *v, int n, int limit)
{
    int count = 0;
    for (int i = 0; i < n; i++) {
        count += v[i] > limit;
    }
    return count;
}

/* The largest of start and the n values, or the smallest with sign -1. */
static int extreme(const int32_t *v, int n, int start, int sign)
{
    int best = start;
    for (int i = 0; i < n; i++) {
        best = v[i] * sign > best * sign ? v[i] : best;
    }
    return best;
}

static void sort(int32_t *v, int n, int passes, int sign)
{
    for (int p = 0; p < passes; p++) {
        for (int i = 0; i + 1 < n; i++) {
            if (v[i] * sign > v[i + 1] * sign) {
                int32_t t = v[i];
                v[i] = v[i + 1];
                v[i + 1] = t;
            }
        }
    }
}

/* --- acordar ------------------------------------------------------------------ */

OUTPUT(acordar_zero) { (void)in; snprintf(out, size, "Terminal restaurado: 0 ratos.\n"); }
OUTPUT(acordar_pairs) { (void)in; snprintf(out, size, "Terminal restaurado: 2 ratos.\n"); }

static const Slip acordar_slips[] = {
    {acordar_zero,
     {"Que valor a variável tinha quando o printf a mostrou?", "What value did the variable have when printf showed it?"},
     {"A variável nasceu valendo 0 e ninguém a mudou. A conta precisa estar no lugar do 0.",
      "The variable was born as 0 and nobody changed it. The calculation must take the place of the 0."}},
    {acordar_pairs,
     {"2 é o número de duplas. E de ratos?", "2 is the number of pairs. And of rats?"},
     {"Você contou as duplas. Cada dupla tem 2 ratos: falta multiplicar.",
      "You counted the pairs. Each pair has 2 rats: a multiplication is missing."}},
};

static void acordar_explain(const MissionInput *in, char *out, size_t size)
{
    (void)in;
    snprintf(out, size, "%s", tell_english() ? "2 pairs of 2 rats: 2 * 2 = 4." : "2 duplas de 2 ratos: 2 * 2 = 4.");
}

/* --- racao -------------------------------------------------------------------- */

static void racao_print(int total, int mean, char *out, size_t size)
{
    snprintf(out, size, "Total: %d\nMedia: %d\n", total, mean);
}

OUTPUT(racao_each) { racao_print(sum_of(in->v, 3), in->v[0] / 3 + in->v[1] / 3 + in->v[2] / 3, out, size); }
OUTPUT(racao_precedence) { racao_print(sum_of(in->v, 3), in->v[0] + in->v[1] + in->v[2] / 3, out, size); }
OUTPUT(racao_two) { racao_print(sum_of(in->v, 2), sum_of(in->v, 2) / 3, out, size); }
OUTPUT(racao_half) { racao_print(sum_of(in->v, 3), sum_of(in->v, 3) / 2, out, size); }
OUTPUT(racao_starter) { snprintf(out, size, "Total: %d\n", (int)in->v[0]); }

static const Slip racao_slips[] = {
    {racao_starter,
     {"Quantos depósitos entraram na conta? E quantas linhas saíram?", "How many depots went into the sum? And how many lines came out?"},
     {"Só o primeiro depósito foi lido. Faltam dois ler() e a linha da média.",
      "Only the first depot was read. Two more ler() and the line with the average are missing."}},
    {racao_each,
     {"1/3 + 1/3 + 2/3 dá 1 no papel. E com int?", "1/3 + 1/3 + 2/3 is 1 on paper. And with int?"},
     {"Você divide cada depósito antes de somar, e cada divisão de int joga fora um resto. Some tudo e divida uma vez só.",
      "You divide each depot before adding, and each int division throws a remainder away. Add everything, then divide once."}},
    {racao_precedence,
     {"Em a + b + c / 3, o que é dividido por 3?", "In a + b + c / 3, what is divided by 3?"},
     {"A divisão vem antes da soma: só o último valor foi dividido. Use parênteses ou guarde o total antes.",
      "Division comes before addition: only the last value was divided. Use parentheses, or keep the total first."}},
    {racao_two,
     {"São três depósitos. Quantos entraram na soma?", "There are three depots. How many went into the sum?"},
     {"A soma parou no segundo valor. O terceiro foi lido, mas não somado, ou nem foi lido.",
      "The sum stopped at the second value. The third was read but not added, or never read."}},
    {racao_half,
     {"A média de três valores divide por quanto?", "The average of three values divides by how much?"},
     {"O total está certo, mas foi dividido por 2. São 3 depósitos.", "The total is right, but it was divided by 2. There are 3 depots."}},
};

static void racao_explain(const MissionInput *in, char *out, size_t size)
{
    int a = (int)in->v[0], b = (int)in->v[1], c = (int)in->v[2];
    int total = a + b + c;
    snprintf(out, size, tell_english() ? "%d + %d + %d = %d, and %d / 3 is %d (with remainder %d, dropped)."
                                  : "%d + %d + %d = %d, e %d / 3 dá %d (com resto %d, que some).",
             a, b, c, total, total, total / 3, total % 3);
}

/* --- porta -------------------------------------------------------------------- */

static void porta_print(int high, int low, char *out, size_t size)
{
    snprintf(out, size, "%s\n", high ? "ventilar" : low ? "aquecer" : "ok");
}

OUTPUT(porta_high) { porta_print(in->v[0] >= 70, in->v[0] < 10, out, size); }
OUTPUT(porta_low) { porta_print(in->v[0] > 70, in->v[0] <= 10, out, size); }
OUTPUT(porta_both) { porta_print(in->v[0] >= 70, in->v[0] <= 10, out, size); }
OUTPUT(porta_starter) { snprintf(out, size, "%s", in->v[0] > 70 ? "ventilar\n" : ""); }
OUTPUT(porta_no_cold) { porta_print(in->v[0] > 70, 0, out, size); }
OUTPUT(porta_loose_else)
{
    int t = in->v[0];
    snprintf(out, size, "%s%s\n", t > 70 ? "ventilar\n" : "", t < 10 ? "aquecer" : "ok");
}

static const Slip porta_slips[] = {
    {porta_starter,
     {"O que o programa mostra quando t não passa de 70?", "What does the program show when t is not above 70?"},
     {"Só o caminho do calor existe. Faltam o do frio e o do \"ok\": um else para cada.",
      "Only the hot path exists. The cold one and \"ok\" are missing: one else for each."}},
    {porta_high,
     {"70 está acima de 70?", "Is 70 above 70?"},
     {"Com >= o próprio 70 já ventila. \"Acima de 70\" não inclui o 70.", "With >= 70 itself already ventilates. \"Above 70\" does not include 70."}},
    {porta_low,
     {"10 está abaixo de 10?", "Is 10 below 10?"},
     {"Com <= o próprio 10 já aquece. \"Abaixo de 10\" não inclui o 10.", "With <= 10 itself already heats. \"Below 10\" does not include 10."}},
    {porta_both,
     {"70 está acima de 70? E 10, abaixo de 10?", "Is 70 above 70? And 10, below 10?"},
     {"As duas comparações incluem o limite. O pedido não inclui: troque >= por > e <= por <.",
      "Both comparisons include the limit. The request does not: change >= to > and <= to <."}},
    {porta_no_cold,
     {"O que acontece com uma leitura de -5?", "What happens to a reading of -5?"},
     {"Todo valor que não é quente cai no \"ok\", até o gelo. Falta perguntar pelo frio antes do último else.",
      "Every value that is not hot falls into \"ok\", even ice. Ask about the cold before the last else."}},
    {porta_loose_else,
     {"Com 71, quantas linhas saíram?", "With 71, how many lines came out?"},
     {"O segundo if não sabe do primeiro, e o else dele roda mesmo quando já ventilou. Ligue os dois: else if.",
      "The second if knows nothing of the first, and its else runs even after ventilating. Join them: else if."}},
};

static void porta_explain(const MissionInput *in, char *out, size_t size)
{
    int t = (int)in->v[0];
    const char *pt = t > 70 ? "%d passa de 70: ventilar." : t < 10 ? "%d fica abaixo de 10: aquecer." : "%d está entre 10 e 70, limites incluídos: ok.";
    const char *en = t > 70 ? "%d is above 70: ventilar." : t < 10 ? "%d is below 10: aquecer." : "%d is between 10 and 70, limits included: ok.";
    snprintf(out, size, tell_english() ? en : pt, t);
}

/* --- ronda -------------------------------------------------------------------- */

static void ronda_print(int sum, char *out, size_t size) { snprintf(out, size, "Soma: %d\n", sum); }

OUTPUT(ronda_starter) { ronda_print(in->v[0], out, size); }
OUTPUT(ronda_count_in) { ronda_print(sum_of(in->v, in->count), out, size); }
OUTPUT(ronda_short) { ronda_print(in->count > 2 ? sum_of(in->v + 1, in->count - 2) : 0, out, size); }
OUTPUT(ronda_last) { ronda_print(in->count > 1 ? in->v[in->count - 1] : 0, out, size); }
OUTPUT(ronda_one) { ronda_print(sum_of(LIST(in)) + 1, out, size); }
OUTPUT(ronda_zero) { (void)in; ronda_print(0, out, size); }

static const Slip ronda_slips[] = {
    {ronda_starter,
     {"Quantas vezes ler() foi chamada?", "How many times was ler() called?"},
     {"A soma recebeu só o n, que é a quantidade. Os sensores ainda não foram lidos: falta o laço.",
      "The sum got only n, which is the count. The sensors were never read: the loop is missing."}},
    {ronda_count_in,
     {"Com que valor a soma começou?", "What value did the sum start with?"},
     {"A quantidade entrou na soma. O acumulador começa em 0: antes de ler qualquer sensor, a soma de nada é 0.",
      "The count went into the sum. The accumulator starts at 0: before any sensor is read, the sum of nothing is 0."}},
    {ronda_short,
     {"Quantas voltas o laço deu? E quantos sensores há?", "How many turns did the loop take? And how many sensors are there?"},
     {"Falta uma volta: o último sensor ficou de fora. De 0 até i < n são n voltas.",
      "One turn is missing: the last sensor was left out. From 0 while i < n makes n turns."}},
    {ronda_last,
     {"O que acontece com a soma no começo de cada volta?", "What happens to the sum at the start of each turn?"},
     {"Só o último valor sobrou. Ou a soma volta a 0 dentro do laço, ou = está no lugar de +=. Crie o acumulador antes do laço.",
      "Only the last value is left. Either the sum goes back to 0 inside the loop, or = is where += should be. Make the accumulator before the loop."}},
    {ronda_one,
     {"A soma de nenhum sensor é quanto?", "What is the sum of no sensors?"},
     {"Sobra exatamente 1: o acumulador começou em 1. Para somar, o começo neutro é 0.",
      "It is off by exactly 1: the accumulator started at 1. For a sum, the neutral start is 0."}},
    {ronda_zero,
     {"Alguma linha dentro do laço muda a soma?", "Does any line inside the loop change the sum?"},
     {"A soma nunca saiu do 0. Ou o laço não roda, ou o valor lido não é somado.",
      "The sum never left 0. Either the loop does not run, or the value read is not added."}},
};

static void ronda_explain(const MissionInput *in, char *out, size_t size)
{
    int n = in->count - 1;
    snprintf(out, size, tell_english() ? "The first %d only says how many. " : "O primeiro %d só diz quantos são. ", (int)in->v[0]);
    if (n == 0) {
        tell_text(out, size, tell_english() ? "With no sensors, the sum is 0." : "Sem sensores, a soma é 0.");
        return;
    }
    for (int i = 1; i <= n && i <= 6; i++) {
        tell_int(out, size, i > 1 ? " + " : "", (int)in->v[i]);
    }
    tell_int(out, size, n > 6 ? " + ... = " : " = ", sum_of(LIST(in)));
    tell_text(out, size, ".");
}

/* --- alarme ------------------------------------------------------------------- */

static void alarme_print(int n, char *out, size_t size) { snprintf(out, size, "Alarmes: %d\n", n); }

OUTPUT(alarme_zero) { (void)in; alarme_print(0, out, size); }
OUTPUT(alarme_equal) { alarme_print(above(in->v, in->count, 99), out, size); }
OUTPUT(alarme_all) { alarme_print(in->count - 1, out, size); }
OUTPUT(alarme_end) { alarme_print(in->count, out, size); }
OUTPUT(alarme_skip) { alarme_print(above(in->v + 1, in->count - 1, 100), out, size); }
OUTPUT(alarme_sum)
{
    int sum = 0;
    for (int i = 0; i < in->count; i++) {
        sum += in->v[i] > 100 ? in->v[i] : 0;
    }
    alarme_print(sum, out, size);
}

static const Slip alarme_slips[] = {
    {alarme_zero,
     {"Que linha faz alarmes crescer? Quantas leituras o laço viu?", "Which line makes alarmes grow? How many readings did the loop see?"},
     {"O contador nunca saiu do 0. Dentro do laço: se x passa de 100, conte mais um; depois leia o próximo x.",
      "The counter never left 0. Inside the loop: if x is above 100, count one more; then read the next x."}},
    {alarme_equal,
     {"100 passa de 100?", "Is 100 above 100?"},
     {"O 100 exato foi contado. \"Passar de 100\" é >, não >=.", "The exact 100 was counted. \"Above 100\" is >, not >=."}},
    {alarme_all,
     {"Toda leitura é um alarme?", "Is every reading an alarm?"},
     {"Você contou todas as leituras. Só conta a que passa de 100: falta o if em volta do contador.",
      "You counted every reading. Only the ones above 100 count: the if around the counter is missing."}},
    {alarme_end,
     {"O -1 é uma leitura ou um aviso?", "Is -1 a reading or a signal?"},
     {"Até o -1 foi contado. Ele só avisa que acabou: teste antes de usar o valor.",
      "Even the -1 was counted. It only says it is over: test before using the value."}},
    {alarme_skip,
     {"O que acontece com a primeira leitura?", "What happens to the first reading?"},
     {"A primeira leitura se perde: o laço lê outra antes de olhar para ela. Use x, e só depois leia o próximo.",
      "The first reading is lost: the loop reads another before looking at it. Use x, and only then read the next."}},
    {alarme_sum,
     {"É para contar ou para somar?", "Is it counting or adding?"},
     {"Você somou os valores altos. Contar é somar 1 a cada alarme.", "You added the high values. Counting is adding 1 per alarm."}},
};

static void alarme_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t high[MISSION_INPUTS];
    int n = 0;
    for (int i = 0; i < in->count; i++) {
        if (in->v[i] > 100) {
            high[n++] = in->v[i];
        }
    }
    if (n == 0) {
        snprintf(out, size, "%s", tell_english() ? "No reading is above 100, so it is 0." : "Nenhuma leitura passa de 100: dá 0.");
        return;
    }
    snprintf(out, size, "%s", tell_english() ? "Above 100: " : "Passam de 100: ");
    tell_values(out, size, high, n);
    tell_int(out, size, tell_english() ? ". That makes " : ". São ", n);
    tell_text(out, size, ".");
}

/* --- maior -------------------------------------------------------------------- */

static void maior_print(int v, char *out, size_t size) { snprintf(out, size, "Maior: %d\n", v); }

OUTPUT(maior_zero) { maior_print(extreme(LIST(in), 0, 1), out, size); }
OUTPUT(maior_count) { maior_print(extreme(LIST(in), in->v[0], 1), out, size); }
OUTPUT(maior_smallest) { maior_print(extreme(LIST(in), in->v[1], -1), out, size); }
OUTPUT(maior_last) { maior_print(in->v[in->count - 1], out, size); }
OUTPUT(maior_first) { maior_print(in->v[1], out, size); }

static const Slip maior_slips[] = {
    {maior_zero,
     {"Se todas as leituras são negativas, quem ganha do 0?", "If every reading is negative, which one beats 0?"},
     {"O maior começou em 0, um valor que ninguém leu. O começo certo é a primeira leitura: ela é a maior de uma só.",
      "largest started at 0, a value nobody read. The right start is the first reading: with -7, -2, -5, the largest goes from -7 to -2 and stays there."}},
    {maior_count,
     {"O primeiro número é uma leitura?", "Is the first number a reading?"},
     {"A quantidade n entrou na disputa. Ela só diz quantas leituras vêm: leia mais uma para começar.",
      "The count n joined the contest. It only says how many readings come: read one more to start with."}},
    {maior_smallest,
     {"A comparação guarda quem é maior ou quem é menor?", "Does the comparison keep the larger or the smaller?"},
     {"Saiu a menor leitura: a comparação está virada.", "The smallest reading came out: the comparison is reversed."}},
    {maior_last,
     {"Quando o valor guardado deve mudar?", "When should the kept value change?"},
     {"Ficou a última leitura: a troca acontece sempre. Troque se x for maior. Como no destaque da Arena, trocar também em empate preserva o mesmo máximo.",
      "The last reading stayed: it changes every time. Update for a larger x. As with the Arena highlight, updating on ties also keeps the same maximum."}},
    {maior_first,
     {"Alguma volta do laço troca o valor guardado?", "Does any turn of the loop change the kept value?"},
     {"Ficou a primeira leitura: as outras não foram comparadas.", "The first reading stayed: the others were not compared."}},
};

static void maior_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s", tell_english() ? "Among " : "Entre ");
    tell_values(out, size, LIST(in));
    tell_int(out, size, tell_english() ? ", the largest is " : ", a maior é ", extreme(LIST(in), in->v[1], 1));
    tell_text(out, size, ".");
}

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
OUTPUT(salas_equal) { salas_print(above(LIST(in), 29), in, out, size); }
OUTPUT(salas_short) { salas_print(in->count > 2 ? above(in->v + 1, in->count - 2, 30) : 0, in, out, size); }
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
    int hot = above(LIST(in), 30);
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

static void reversed(const int32_t *v, int n, int32_t *out)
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
    sort(v, n, passes, sign);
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
    sort(v, n, 1, 1);
    snprintf(out, size, "%s", tell_english() ? "After one pass: " : "Depois de uma passada: ");
    tell_values(out, size, v, n);
    sort(v, n, n, 1);
    tell_text(out, size, tell_english() ? ". In order: " : ". Em ordem: ");
    tell_values(out, size, v, n);
    tell_text(out, size, ".");
}

/* --- troca -------------------------------------------------------------------- */

static void troca_print(int a, int b, char *out, size_t size) { snprintf(out, size, "a=%d b=%d\n", a, b); }

OUTPUT(troca_nothing) { troca_print(in->v[0], in->v[1], out, size); }
OUTPUT(troca_both_b) { troca_print(in->v[1], in->v[1], out, size); }
OUTPUT(troca_both_a) { troca_print(in->v[0], in->v[0], out, size); }

static const Slip troca_slips[] = {
    {troca_nothing,
     {"a = b muda a variável de quem, a sua ou a de quem chamou?", "Whose variable does a = b change, yours or the caller's?"},
     {"Nada mudou fora da função. a e b são cópias dos endereços; para mexer no que mora lá, escreva em *a e *b.",
      "Nothing changed outside the function. a and b are copies of the addresses; to change what lives there, write to *a and *b."}},
    {troca_both_b,
     {"Depois de *a = *b, onde está o valor antigo de *a?", "After *a = *b, where is the old value of *a?"},
     {"As duas ficaram com o valor de b: o de a foi apagado antes de ser copiado. Guarde-o numa variável.",
      "Both got b's value: a's was erased before it was copied. Keep it in a variable."}},
    {troca_both_a,
     {"Depois de *b = *a, onde está o valor antigo de *b?", "After *b = *a, where is the old value of *b?"},
     {"As duas ficaram com o valor de a: o de b foi apagado antes de ser copiado. Guarde-o numa variável.",
      "Both got a's value: b's was erased before it was copied. Keep it in a variable."}},
};

static void troca_explain(const MissionInput *in, char *out, size_t size)
{
    int a = (int)in->v[0], b = (int)in->v[1];
    snprintf(out, size, tell_english() ? "a had %d and b had %d. Afterwards, a has %d and b has %d." : "a tinha %d e b tinha %d. Depois, a tem %d e b tem %d.", a, b, b, a);
}

/* --- extremos ----------------------------------------------------------------- */

static void extremos_print(int lo, int hi, char *out, size_t size) { snprintf(out, size, "menor=%d maior=%d\n", lo, hi); }

OUTPUT(extremos_no_max) { extremos_print(extreme(LIST(in), in->v[1], -1), in->v[1], out, size); }
OUTPUT(extremos_zero) { extremos_print(extreme(LIST(in), 0, -1), extreme(LIST(in), 0, 1), out, size); }
OUTPUT(extremos_swapped) { extremos_print(extreme(LIST(in), in->v[1], 1), extreme(LIST(in), in->v[1], -1), out, size); }
OUTPUT(extremos_starter) /* reads v[n], a zero in the test's array */
{
    extremos_print(extreme(LIST(in), in->v[1] < 0 ? in->v[1] : 0, -1), in->v[1], out, size);
}

static const Slip extremos_slips[] = {
    {extremos_starter,
     {"Com i <= n, qual é o último índice lido? Ele é seu?", "With i <= n, which is the last index read? Is it yours?"},
     {"São dois problemas: o laço lê v[n], que fica depois do último valor, e *maior nunca muda.",
      "There are two problems: the loop reads v[n], past the last value, and *max_val never changes."}},
    {extremos_no_max,
     {"Que linha muda *maior dentro do laço?", "Which line changes *max_val inside the loop?"},
     {"*menor está certo. *maior ficou com o primeiro valor: falta a comparação dele.",
      "*min_val is right. *max_val kept the first value: its comparison is missing."}},
    {extremos_zero,
     {"0 está na lista?", "Is 0 in the list?"},
     {"Os dois começaram em 0, que talvez nem esteja na lista. Comece com v[0], um valor de verdade.",
      "Both started at 0, which may not even be in the list. Start with v[0], a real value."}},
    {extremos_swapped,
     {"Quem recebe o menor valor?", "Who gets the smallest value?"},
     {"As respostas saíram trocadas: confira qual ponteiro recebe qual.", "The answers came out swapped: check which pointer gets which."}},
};

static void extremos_explain(const MissionInput *in, char *out, size_t size)
{
    maior_explain(in, out, size);
    tell_int(out, size, tell_english() ? " The smallest is " : " A menor é ", extreme(LIST(in), in->v[1], -1));
    tell_text(out, size, ".");
}

/* --- duplica ------------------------------------------------------------------ */

OUTPUT(duplica_zeros)
{
    int32_t zeros[MISSION_INPUTS] = {0};
    tell_spaced(zeros, in->count - 1, out, size);
}

static const Slip duplica_slips[] = {
    {duplica_zeros,
     {"O teste zera o original antes de olhar a cópia. São dois lugares ou um só?", "The test zeroes the original before looking at the copy. Are they two places or one?"},
     {"A cópia está cheia de zeros: ou nada foi copiado para o bloco novo, ou o endereço devolvido é o do original.",
      "The copy is full of zeros: either nothing was copied to the new block, or the address returned is the original's."}},
};

static void duplica_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s", tell_english() ? "The original is erased; the copy must still hold " : "O original é apagado; a cópia ainda precisa ter ");
    tell_values(out, size, LIST(in));
    tell_text(out, size, ".");
}

/* --- filtro ------------------------------------------------------------------- */

/* The values with the remainder asked for, in the order asked for. */
static int filtered(const MissionInput *in, bool even, bool backwards, int32_t *kept)
{
    int n = in->count - 1;
    int k = 0;
    for (int i = 0; i < n; i++) {
        int32_t v = in->v[backwards ? n - i : 1 + i];
        if ((v % 2 == 0) == even) {
            kept[k++] = v;
        }
    }
    return k;
}

OUTPUT(filtro_order)
{
    int32_t kept[MISSION_INPUTS];
    tell_spaced(kept, filtered(in, true, false, kept), out, size);
}

OUTPUT(filtro_odd)
{
    int32_t kept[MISSION_INPUTS];
    tell_spaced(kept, filtered(in, false, true, kept), out, size);
}

OUTPUT(filtro_all)
{
    int32_t back[MISSION_INPUTS];
    reversed(in->v + 1, in->count - 1, back);
    tell_spaced(back, in->count - 1, out, size);
}

static const Slip filtro_slips[] = {
    {filtro_order,
     {"Qual par deve sair primeiro?", "Which even value must come out first?"},
     {"Os pares estão certos, mas na ordem de entrada. Mostre do último guardado até o índice 0.",
      "The even values are right, but in the order they came in. Print from the last one kept down to index 0."}},
    {filtro_odd,
     {"x % 2 vale quanto quando x é par?", "What is x % 2 when x is even?"},
     {"Saíram os ímpares. Um número par deixa resto 0: x % 2 == 0.", "The odd ones came out. An even number leaves remainder 0: x % 2 == 0."}},
    {filtro_all,
     {"Todos os valores que saíram são pares?", "Are all the values that came out even?"},
     {"Nada foi filtrado. Guarde o valor só se x % 2 == 0, e conte quantos guardou.",
      "Nothing was filtered. Keep the value only if x % 2 == 0, and count how many you kept."}},
};

static void filtro_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t kept[MISSION_INPUTS];
    int n = filtered(in, true, true, kept);
    if (n == 0) {
        snprintf(out, size, "%s", tell_english() ? "No value is even: only the line break comes out." : "Nenhum valor é par: só sai a quebra de linha.");
        return;
    }
    snprintf(out, size, "%s", tell_english() ? "The even ones, last to first: " : "Os pares, do último ao primeiro: ");
    tell_values(out, size, kept, n);
    tell_text(out, size, ".");
}

/* --- the table ---------------------------------------------------------------- */

static const Teaching table[] = {
    {"acordar",
     {"Uma variável é uma caixa com nome: guarda um número para usar depois. Dê a ela o resultado de uma conta, e o printf troca o %d pelo valor que estiver lá. Exemplo: int n = 3 * 2; guarda 6.",
      "A variable is a box with a name: it keeps a number for later. Give it the result of a calculation, and printf swaps %d for the value in it. Example: int n = 3 * 2; stores 6."},
     {"A conta roda uma vez e o resultado fica na variável. O printf não sabe da conta: só lê o que está guardado. Mude a conta, e a mensagem muda sozinha.",
      "The calculation runs once and its result stays in the variable. printf knows nothing about it: it only reads what is kept. Change the calculation and the message follows."},
     {"Uma variável para cada ideia: duplas, ratos por dupla e o produto. Fica mais comprido, e conta melhor a história.",
      "One variable per idea: pairs, rats per pair and the product. It is longer, and tells the story better."},
     SLIPS(acordar_slips), acordar_explain, false},
    {"racao",
     {"Cada ler() entrega o próximo valor, uma vez só: guarde cada um. Para a média, primeiro some tudo, depois divida. Com int, dividir joga fora o resto. Para 2, 3 e 6, (2 + 3 + 6) / 3 dá 3.",
      "Each ler() hands over the next value, only once: keep each one. For the average, add everything first, then divide. With int, dividing drops the remainder. For 2, 3 and 6, (2 + 3 + 6) / 3 gives 3."},
     {"Você só dividiu no fim, com o total completo. Assim no máximo um resto se perde, e é o que o pedido quer: a média inteira.",
      "You only divided at the end, with the whole total. So at most one remainder is lost, which is what was asked: the whole average."},
     {"Sem três variáveis: um acumulador que começa em 0 e recebe cada ler(). Funciona igual com 3 depósitos ou com 300.",
      "Without three variables: an accumulator that starts at 0 and receives each ler(). It works the same for 3 depots or for 300."},
     SLIPS(racao_slips), racao_explain, false},
    {"porta",
     {"Um if escolhe um caminho. Com else if, as perguntas são feitas em ordem, e só o primeiro sim roda. Pense nos limites: 70 ainda é ok, 71 não. Em if (t < 10), 9 entra e 10 fica de fora.",
      "An if picks a path. With else if, the questions are asked in order, and only the first yes runs. Think about the limits: 70 is still ok, 71 is not. In if (t < 10), 9 enters and 10 stays out."},
     {"As três respostas cobrem todos os números e nunca duas ao mesmo tempo. Quem chega ao último else já disse não às outras perguntas.",
      "The three answers cover every number and never two at once. Whatever reaches the last else has already said no to the other questions."},
     {"Comece pelo meio: t >= 10 && t <= 70 é ok. O que sobra é quente ou frio. A ordem das perguntas é sua escolha.",
      "Start from the middle: t >= 10 && t <= 70 is ok. What is left is hot or cold. The order of the questions is your choice."},
     SLIPS(porta_slips), porta_explain, false},
    {"ronda",
     {"Um acumulador guarda o total até agora. Crie-o antes do laço, valendo 0: a soma de nada. A cada volta, leia um valor e some. Com 5, 1 e 4, soma += ler(); faz 0 → 5 → 6 → 10.",
      "An accumulator holds the total so far. Make it before the loop, worth 0: the sum of nothing. On each turn, read a value and add it. With 5, 1 and 4, sum += ler(); goes 0 → 5 → 6 → 10."},
     {"Invariante: antes de cada volta, a soma é o total dos sensores já lidos. Vale no começo (nenhum lido, 0), cada volta mantém, e no fim todos foram lidos.",
      "Invariant: before each turn, the sum is the total of the sensors read so far. It holds at the start (none read, 0), each turn keeps it, and at the end all were read."},
     {"while (n-- > 0) soma += ler(); usa o próprio n como contador. O invariante muda: n passa a ser quantos faltam.",
      "while (n-- > 0) sum += ler(); uses n itself as the counter. The invariant changes: n becomes how many are left."},
     SLIPS(ronda_slips), ronda_explain, true},
    {"alarme",
     {"O -1 não é uma leitura, é o aviso de que acabou: teste antes de usar. Um contador é um acumulador que soma 1. Começa em 0: nenhum alarme visto ainda. Em 8, -1, 9, pare antes de ler o 9.",
      "The -1 is not a reading, it says it is over: test before using. A counter is an accumulator that adds 1. It starts at 0: no alarm seen yet. With 8, -1, 9, stop before reading 9."},
     {"Invariante: no teste do while, x é uma leitura ainda não contada, e alarmes conta só as anteriores. Quando x é -1, não falta nenhuma.",
      "Invariant: at the while's test, x is a reading not counted yet, and alarms counts only the earlier ones. When x is -1, none is missing."},
     {"while ((x = ler()) != -1) lê e testa na mesma linha: um ler() só no programa inteiro.",
      "while ((x = ler()) != -1) reads and tests on the same line: a single ler() in the whole program."},
     SLIPS(alarme_slips), alarme_explain, true},
    {"maior",
     {"Guarde o maior até agora. Com que valor começar? Não com 0: ninguém leu esse 0. A primeira leitura serve: com -7, -2, -5, o maior passa de -7 para -2 e fica lá. Depois compare as outras.",
      "Keep the largest so far. What to start with? Not 0: nobody read that 0. The first reading works: with -7, -2, -5, the largest goes from -7 to -2 and stays there. Then compare the others."},
     {"Invariante: antes de cada volta, o valor guardado é o maior entre os já lidos. Começou verdadeiro com a primeira leitura, e cada comparação o mantém.",
      "Invariant: before each turn, the kept value is the largest read so far. It was true from the first reading, and each comparison keeps it."},
     {"Guardar tudo num vetor e lembrar só o índice do maior: gasta memória, mas depois você também sabe onde ele estava.",
      "Keep everything in an array and remember only the index of the largest: it takes memory, but then you also know where it was."},
     SLIPS(maior_slips), maior_explain, true},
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
    {"troca",
     {"Uma função recebe cópias. Para mexer na variável de quem chamou, ela recebe o endereço: a diz onde, *a é o que mora lá. Guarde um dos valores antes de escrever por cima.",
      "A function gets copies. To change the caller's variable, it receives the address: a says where, *a is what lives there. Keep one of the values before writing over it."},
     {"Você escreveu nos endereços, não nas cópias. E nenhum valor se perdeu: quando um foi apagado, já estava guardado em outro lugar.",
      "You wrote to the addresses, not to the copies. And no value was lost: when one was erased, it was already kept somewhere else."},
     {"Sem variável extra: some em *a, e tire as diferenças. Funciona, mas quebra se a e b forem o mesmo endereço.",
      "Without an extra variable: add into *a, then take the differences. It works, but breaks if a and b are the same address."},
     SLIPS(troca_slips), troca_explain, false},
    {"extremos",
     {"return devolve um valor só. Para dar dois, escreva nos endereços que recebeu: *menor e *maior. Comece os dois com v[0], um valor da lista, e compare do índice 1 até n - 1.",
      "return gives back a single value. To give two, write to the addresses you received: *min_val and *max_val. Start both with v[0], a value of the list, and compare from index 1 to n - 1."},
     {"Invariante: antes de cada volta, *menor e *maior são os extremos dos valores já vistos. As respostas já estão na casa de quem chamou: não há o que devolver.",
      "Invariant: before each turn, *min_val and *max_val are the extremes of the values seen so far. The answers are already in the caller's home: there is nothing to return."},
     {"Andar com um ponteiro: p começa em v e vai até v + n. É o mesmo laço, sem índice.",
      "Walk with a pointer: p starts at v and goes up to v + n. It is the same loop, without an index."},
     SLIPS(extremos_slips), extremos_explain, true},
    {"duplica",
     {"As variáveis de uma função somem quando ela termina, vetores também. malloc reserva um bloco que fica até alguém dar free. Peça n * sizeof(int) bytes, copie, e devolva o endereço.",
      "A function's variables vanish when it ends, arrays too. malloc reserves a block that stays until somebody frees it. Ask for n * sizeof(int) bytes, copy, and return the address."},
     {"O bloco não pertence à função: ela termina e ele continua. Quem recebeu o endereço virou dono, e por isso o free é dele.",
      "The block does not belong to the function: it ends and the block goes on. Whoever got the address became the owner, so the free is theirs."},
     {"calloc no lugar de malloc já entrega tudo em 0. Ou copiar com dois ponteiros que andam juntos: *p++ = *v++.",
      "calloc instead of malloc hands everything over as 0. Or copy with two pointers walking together: *p++ = *v++."},
     SLIPS(duplica_slips), duplica_explain, false},
    {"filtro",
     {"O tamanho só é conhecido rodando: peça ao malloc n * sizeof(int) bytes. Um contador diz quantos pares já guardou, e também onde entra o próximo. No fim, free.",
      "The size is only known while running: ask malloc for n * sizeof(int) bytes. A counter says how many even values you kept, and also where the next one goes. At the end, free."},
     {"Invariante: as casas de 0 até quantos - 1 têm os pares já lidos, em ordem. Por isso quantos serve de contagem e de endereço. E o bloco foi devolvido: nada vaza.",
      "Invariant: the cells from 0 to quantos - 1 hold the even values read so far, in order. So quantos is both a count and a place. And the block was given back: nothing leaks."},
     {"Guardar todos e filtrar só na hora de mostrar. O bloco é do mesmo tamanho, e some um contador.",
      "Keep them all and filter only when printing. The block has the same size, and one counter disappears."},
     SLIPS(filtro_slips), filtro_explain, true},
};

const Teaching *teaching_for(const Mission *m)
{
    const struct {
        const Teaching *list;
        size_t count;
    } parts[] = {
        {table, sizeof table / sizeof table[0]},
        {structure_teachings, STRUCTURE_TEACHINGS},
        {algorithm_teachings, ALGORITHM_TEACHINGS},
        {bridge_teachings, BRIDGE_TEACHINGS},
    };
    for (size_t p = 0; p < sizeof parts / sizeof parts[0]; p++) {
        for (size_t i = 0; i < parts[p].count; i++) {
            if (strcmp(parts[p].list[i].id, m->id) == 0) {
                return &parts[p].list[i];
            }
        }
    }
    return NULL;
}

const Teaching *teaching_of(int mission)
{
    return teaching_for(mission_at(mission));
}

/* Recognizes how the player actually solved the mission using AST facts
 * and execution cost, so R-07 never ignores recursion or re-suggests the
 * exact technique already written. */
static bool is_id(const Teaching *t, const char *id)
{
    return t != NULL && strcmp(t->id, id) == 0;
}

const char *teaching_why(const Teaching *t, const Mission *m, const MissionReport *rep, Lang lang)
{
    if (t == NULL) return "";
    if (rep == NULL) return t->why[lang];
    const VmFacts *f = &rep->facts;
    int par = m != NULL ? m->par : 0;

    if (is_id(t, "mdc")) {
        if (f->recursive && f->modulos > 0) {
            return lang == LANG_EN
                ? "Recursive Euclid: each call shrinks (a, b) to (b, a % b) while keeping the same divisor, until the base case b == 0 returns a."
                : "Euclides recursivo: cada chamada encolhe (a, b) para (b, a % b) mantendo o mesmo divisor, até o caso-base b == 0 devolver a.";
        }
        if (f->recursive && f->modulos == 0) {
            return lang == LANG_EN
                ? "Recursive subtraction: subtracting the smaller from the larger preserves every common divisor until the numbers meet."
                : "Subtração recursiva: tirar o menor do maior preserva todo divisor comum até os números se encontrarem.";
        }
        if (f->loops > 0 && par > 0 && rep->steps > par * 2) {
            return lang == LANG_EN
                ? "Direct divisor search: testing candidates guarantees the largest divisor of both, though it takes more steps on larger pairs."
                : "Busca direta de divisores: testar candidatos garante achar o maior divisor comum, mas gasta mais passos em pares maiores.";
        }
        if (f->loops > 0 && f->modulos == 0) {
            return lang == LANG_EN
                ? "Iterative subtraction: reducing the larger by the smaller keeps the same GCD until b reaches 0 or both match."
                : "Euclides por subtração: diminuir o maior pelo menor mantém o mesmo mdc até chegarem ao divisor comum.";
        }
        return t->why[lang];
    }

    if (is_id(t, "limita") && f->ternaries > 0) {
        return lang == LANG_EN
            ? "Compact conditional expression: the ternary operator evaluates the lower bound, the upper bound, or keeps the value in one return."
            : "Expressão condicional direta: o ternário resolve o limite inferior, o superior e o meio num único return.";
    }

    if (is_id(t, "degraus") && !f->recursive && f->loops > 0) {
        return lang == LANG_EN
            ? "Bottom-up dynamic programming: your loop builds each step from the three before it, with no recursion stack at all."
            : "Programação dinâmica de baixo para cima: o laço constrói cada degrau a partir dos três anteriores, sem pilha de recursão.";
    }

    if (is_id(t, "arvore") && !f->recursive && f->loops > 0) {
        return lang == LANG_EN
            ? "Iterative traversal: your loop walks the tree explicitly without relying on recursive call frames."
            : "Percurso iterativo: o laço percorre a árvore sem depender da pilha de chamadas recursivas.";
    }

    if (t->loop && f->loops == 0 && f->recursive) {
        return tr(S_LS_NO_LOOP);
    }
    return t->why[lang];
}

const char *teaching_other(const Teaching *t, const Mission *m, const MissionReport *rep, Lang lang)
{
    if (t == NULL) return "";
    if (rep == NULL) return t->other[lang];
    const VmFacts *f = &rep->facts;
    int par = m != NULL ? m->par : 0;

    if (is_id(t, "mdc")) {
        if (f->recursive && f->modulos > 0) {
            return lang == LANG_EN
                ? "Iterative Euclid: while (b != 0) { int r = a % b; a = b; b = r; } avoids call-stack depth and uses constant memory."
                : "Euclides iterativo: while (b != 0) { int r = a % b; a = b; b = r; } usa memória fixa, sem empilhar chamadas.";
        }
        if (f->loops > 0 && par > 0 && rep->steps > par * 2) {
            return lang == LANG_EN
                ? "Euclid's algorithm: replace (a, b) with (b, a % b) via a while loop or recursion mdc(b, a % b) to drop steps drastically."
                : "Algoritmo de Euclides: troque (a, b) por (b, a % b) com while ou recursão mdc(b, a % b) para cortar drasticamente os passos.";
        }
        if (f->modulos == 0) {
            return lang == LANG_EN
                ? "With remainder %: a % b skips many subtractions at once, either in a while loop or recursively with return mdc(b, a % b)."
                : "Com resto %: a % b pula várias subtrações de uma vez, tanto com while quanto na recursão return mdc(b, a % b).";
        }
        /* Iterative Euclid with % -> suggest recursion (the default updated t->other) */
        return t->other[lang];
    }

    if (is_id(t, "acordar") && f->variables >= 3) {
        return lang == LANG_EN
            ? "More direct: one variable int ratos = 2 * 2; keeps the code short when the formula is already clear."
            : "Mais direto: uma só variável int ratos = 2 * 2; deixa o código enxuto quando a conta já é clara.";
    }
    if (is_id(t, "racao") && f->loops > 0) {
        return lang == LANG_EN
            ? "Three named variables (a, b, c): for a fixed count of three depots, naming each reading makes the formula obvious at a glance."
            : "Três variáveis nomeadas (a, b, c): quando são só três depósitos, dar nome a cada leitura deixa a fórmula imediata.";
    }
    if (is_id(t, "ronda") && f->whiles > 0 && f->fors == 0) {
        return lang == LANG_EN
            ? "With for (int i = 0; i < n; i++): keeps n intact in case you need the original count afterwards."
            : "Com for (int i = 0; i < n; i++): preserva o valor de n caso você precise da quantidade original depois.";
    }
    if (is_id(t, "ronda") && f->recursive && f->loops == 0) {
        return lang == LANG_EN
            ? "With a loop: for (int i = 0; i < n; i++) soma += ler(); runs in constant stack space for any n."
            : "Com laço: for (int i = 0; i < n; i++) soma += ler(); usa pilha constante para qualquer n.";
    }
    if (is_id(t, "alarme") && f->ler_calls == 1) {
        return lang == LANG_EN
            ? "Two separate ler() calls (one before the while, one at the end): avoids assignment inside the condition, which some teams prefer."
            : "Dois ler() separados (um antes do while e outro no fim): evita atribuição dentro da condição e separa leitura de teste.";
    }
    if (is_id(t, "maior") && f->arrays > 0) {
        return lang == LANG_EN
            ? "Without an array: keep only the best value so far in one int. That uses O(1) memory even for millions of readings."
            : "Sem vetor: guarde só o maior até agora numa única variável int. Gasta memória fixa O(1) mesmo com milhões de leituras.";
    }
    if (is_id(t, "limita") && f->ternaries > 0) {
        return lang == LANG_EN
            ? "Guard clauses with if/return: each bound gets its own clear line, making edge cases effortless to read and debug."
            : "Com if e return separados: cada limite fica numa linha explícita, facilitando leitura e depuração passo a passo.";
    }
    if (is_id(t, "salas") && f->recursive) {
        return lang == LANG_EN
            ? "With a for loop: repeat n times with an accumulator, using constant stack space even for thousands of rooms."
            : "Com laço for: repita n vezes num contador, usando espaço de pilha fixo mesmo para milhares de salas.";
    }
    if (is_id(t, "inverter") && f->recursive && f->loops == 0) {
        return lang == LANG_EN
            ? "With an array: read into v[0..n-1] and print backwards from n - 1 to 0, avoiding deep call stacks."
            : "Com vetor: leia em v[0..n-1] e imprima de n - 1 até 0, evitando depender do tamanho da pilha de chamadas.";
    }
    if (is_id(t, "troca") && f->variables == 0) {
        return lang == LANG_EN
            ? "With a temporary int t = *a: works even if a and b point to the same address and never risks integer overflow."
            : "Com variável auxiliar int t = *a: funciona mesmo se a e b forem o mesmo endereço e nunca sofre overflow.";
    }
    if (is_id(t, "duplica") && f->uses_calloc) {
        return lang == LANG_EN
            ? "With malloc(n * sizeof(int)): skips zeroing memory you are about to overwrite immediately."
            : "Com malloc(n * sizeof(int)): evita zerar antes a memória que você já vai preencher logo em seguida.";
    }
    if (is_id(t, "pilha") && f->recursive && f->loops == 0) {
        return lang == LANG_EN
            ? "With an explicit array stack: pushing and popping by index topo avoids stack overflow on deeply nested inputs."
            : "Com pilha explícita em vetor: empilhar e desempilhar com o índice topo evita estourar a pilha em entradas fundas.";
    }
    if (is_id(t, "arvore") && !f->recursive && f->loops > 0) {
        return lang == LANG_EN
            ? "Recursive height: return 1 + max(altura(n->esq), altura(n->dir)); expresses the tree definition in four lines."
            : "Por recursão: return 1 + maior(altura(n->esq), altura(n->dir)); traduz a definição de árvore em poucas linhas.";
    }
    if (is_id(t, "degraus") && !f->recursive && f->loops > 0) {
        return lang == LANG_EN
            ? "Top-down recursion with memoization: keep a cache array and compute caminhos(n) on demand, storing each result once."
            : "Recursão com memoização (top-down): calcule caminhos(n) sob demanda e guarde cada resultado na tabela na primeira vez.";
    }

    return t->other[lang];
}
