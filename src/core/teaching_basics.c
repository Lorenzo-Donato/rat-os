/* Slips and texts of acts 1 and 2: variables, conditions and loops. */
#include <stdio.h>

#include "core/teaching_lists.h"
#include "core/teaching_parts.h"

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
OUTPUT(alarme_equal) { alarme_print(count_above(in->v, in->count, 99), out, size); }
OUTPUT(alarme_all) { alarme_print(in->count - 1, out, size); }
OUTPUT(alarme_end) { alarme_print(in->count, out, size); }
OUTPUT(alarme_skip) { alarme_print(count_above(in->v + 1, in->count - 1, 100), out, size); }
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

OUTPUT(maior_zero) { maior_print(extreme_of(LIST(in), 0, 1), out, size); }
OUTPUT(maior_count) { maior_print(extreme_of(LIST(in), in->v[0], 1), out, size); }
OUTPUT(maior_smallest) { maior_print(extreme_of(LIST(in), in->v[1], -1), out, size); }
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

void maior_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s", tell_english() ? "Among " : "Entre ");
    tell_values(out, size, LIST(in));
    tell_int(out, size, tell_english() ? ", the largest is " : ", a maior é ", extreme_of(LIST(in), in->v[1], 1));
    tell_text(out, size, ".");
}

/* --- the table ---------------------------------------------------------------- */

const Teaching basic_teachings[BASIC_TEACHINGS] = {
    {"acordar",
     {"Todo programa começa na main(). Uma variável é uma caixa com nome: guarda um número para usar depois. Dê a ela o resultado de uma conta, e o printf troca o %d pelo valor que estiver lá. Exemplo: int n = 3 * 2; guarda 6.",
      "Every program starts at main(). A variable is a box with a name: it keeps a number for later. Give it the result of a calculation, and printf swaps %d for the value in it. Example: int n = 3 * 2; stores 6."},
     {"A conta roda uma vez e o resultado fica na variável. O printf não sabe da conta: só lê o que está guardado. Mude a conta, e a mensagem muda. O return 0; do fim diz que deu tudo certo.",
      "The calculation runs once and its result stays in the variable. printf knows nothing about it: it only reads what is kept. Change the calculation and the message follows. The return 0; at the end says all went well."},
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
};
