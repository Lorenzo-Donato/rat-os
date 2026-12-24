/* Slips and texts of act 10. The mistake these missions are about, a data
 * race, is not a wrong output: the RatVM names it (S_FAULT_RACE). */
#include <stdio.h>

#include "core/teaching_lists.h"
#include "core/teaching_parts.h"

/* --- turno -------------------------------------------------------------------- */

OUTPUT(turno_same) { snprintf(out, size, "Dobro: %d\n", (int)in->v[0]); }
OUTPUT(turno_twice) { snprintf(out, size, "Dobro: %d\n", (int)in->v[0] * 4); }

static const Slip turno_slips[] = {
    {turno_same,
     {"A thread mudou o x da main ou uma cópia?", "Did the thread change main's x or a copy?"},
     {"O x não mudou. A thread precisa gravar em *p, o endereço que a main lhe passou.",
      "x did not change. The thread must write to *p, the address main gave it."}},
    {turno_twice,
     {"Quantas vezes o número foi dobrado?", "How many times was the number doubled?"},
     {"Saiu quatro vezes o número: a thread dobrou, e alguém dobrou de novo.", "It came out four times the number: the thread doubled it, and someone doubled it again."}},
};

static void turno_explain(const MissionInput *in, char *out, size_t size)
{
    int x = (int)in->v[0];
    snprintf(out, size, tell_english() ? "The thread receives the address of x, which is %d, and leaves %d there." : "A thread recebe o endereço de x, que vale %d, e deixa %d lá.", x, 2 * x);
}

/* --- metades ------------------------------------------------------------------ */

static void sum_from(const MissionInput *in, int from, int to, char *out, size_t size)
{
    snprintf(out, size, "Soma: %d\n", sum_of(in->v + 1 + from, to - from));
}

OUTPUT(metades_first) { sum_from(in, 0, (int)in->v[0] / 2, out, size); }
OUTPUT(metades_second) { sum_from(in, (int)in->v[0] / 2, (int)in->v[0], out, size); }
OUTPUT(metades_odd) { sum_from(in, 0, (int)in->v[0] / 2 * 2, out, size); }

static const Slip metades_slips[] = {
    {metades_first,
     {"Quem soma os valores de n / 2 em diante?", "Who adds the values from n / 2 on?"},
     {"Só a primeira metade entrou. Crie outra Parte, de n / 2 a n, dê-a a outra thread e junte as duas somas.",
      "Only the first half went in. Make another Part, from n / 2 to n, give it to another thread and join both sums."}},
    {metades_second,
     {"As duas somas entraram no printf?", "Did both sums go into the printf?"},
     {"Só a segunda metade saiu. O total é a.soma + b.soma.", "Only the second half came out. The total is a.sum + b.sum."}},
    {metades_odd,
     {"Com 5 valores, quantos cada thread leva?", "With 5 values, how many does each thread take?"},
     {"Com n ímpar sobrou o último: a segunda parte vai até n, e não até n / 2 * 2.",
      "With an odd n the last one was left: the second part goes up to n, not to n / 2 * 2."}},
};

static void metades_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    int first = sum_of(in->v + 1, n / 2);
    int second = sum_of(in->v + 1 + n / 2, n - n / 2);
    snprintf(out, size, tell_english() ? "From 0 to %d: %d. From %d to %d: %d. Together, %d." : "De 0 a %d: %d. De %d a %d: %d. Juntas, %d.",
             n / 2 - 1, first, n / 2, n - 1, second, first + second);
}

/* --- cofre -------------------------------------------------------------------- */

static void safe_with(int v, char *out, size_t size) { snprintf(out, size, "Cofre: %d\n", v); }

OUTPUT(cofre_first) { safe_with((int)(in->v[0] * in->v[1]), out, size); }
OUTPUT(cofre_second) { safe_with((int)(in->v[0] * in->v[2]), out, size); }
OUTPUT(cofre_once) { safe_with((int)(in->v[1] + in->v[2]), out, size); }

static const Slip cofre_slips[] = {
    {cofre_first,
     {"As duas threads foram criadas? Com que argumento?", "Were both threads created? With which argument?"},
     {"Só os queijos de a chegaram ao cofre. Falta a segunda thread, com &b.", "Only the cheeses of a reached the safe. The second thread, with &b, is missing."}},
    {cofre_second,
     {"cofre += valor ou cofre = valor?", "safe += amount or safe = amount?"},
     {"Só os queijos de b ficaram. Some ao que já está no cofre em vez de gravar por cima.",
      "Only the cheeses of b stayed. Add to what is in the safe instead of writing over it."}},
    {cofre_once,
     {"Quantas voltas cada thread dá?", "How many turns does each thread take?"},
     {"Cada thread guardou uma vez só. O laço repete vezes vezes.", "Each thread put its cheese away only once. The loop repeats as many times as asked."}},
};

static void cofre_explain(const MissionInput *in, char *out, size_t size)
{
    int times = (int)in->v[0], a = (int)in->v[1], b = (int)in->v[2];
    snprintf(out, size, tell_english() ? "%d time(s) %d is %d, and %d time(s) %d is %d. In the safe: %d."
                                       : "%d vez(es) %d dá %d, e %d vez(es) %d dá %d. No cofre: %d.",
             times, a, times * a, times, b, times * b, times * (a + b));
}

const Teaching thread_teachings[THREAD_TEACHINGS] = {
    {"turno",
     {"Uma thread é outra função andando ao mesmo tempo, na mesma memória. thrd_create a põe para andar; thrd_join espera ela acabar. Entre os dois, ninguém sabe quem está na frente: o resultado só é seu depois do join.",
      "A thread is another function running at the same time, in the same memory. thrd_create sets it going; thrd_join waits for it to end. Between the two nobody knows who is ahead: the result is yours only after the join."},
     {"O join põe ordem: tudo o que a thread fez acontece antes do que vem depois dele. Sem ele, a main leria x antes ou depois da conta, conforme a sorte.",
      "The join sets the order: all the thread did happens before what comes after it. Without it, main would read x before or after the sum, depending on luck."},
     {"Devolva o resultado em vez de gravar em x: return *p * 2; na thread, e thrd_join(t, &r); na main, que recebe o número em r.",
      "Return the result instead of writing to x: return *p * 2; in the thread, and thrd_join(t, &r); in main, which gets the number in r."},
     SLIPS(turno_slips), turno_explain, false},
    {"metades",
     {"O jeito mais seguro de dividir é não ter nada em comum. Cada thread recebe o endereço da sua Parte: onde começa, onde acaba e onde pôr a soma. Crie as duas antes de esperar, ou uma só anda depois da outra.",
      "The safest way to split is to share nothing. Each thread gets the address of its own Part: where it starts, where it ends and where to put the sum. Create both before waiting, or one only runs after the other."},
     {"As duas leem v, e ler junto não atrapalha. Cada uma grava só na sua soma, então nem mutex é preciso. A main junta quando as duas já acabaram.",
      "Both read v, and reading together harms nobody. Each writes only to its own sum, so not even a mutex is needed. main joins them once both have ended."},
     {"Uma thread só: ela soma a primeira metade enquanto a própria main soma a outra. Aqui a missão pede duas, para treinar.",
      "Just one thread: it adds the first half while main itself adds the other. Here the mission asks for two, as training."},
     SLIPS(metades_slips), metades_explain, true},
    {"cofre",
     {"cofre += valor são três passos: ler, somar, gravar. Se duas threads leem o mesmo número, uma das somas se perde: é a corrida de dados. O mutex é uma porta com uma chave só: quem tranca passa, a outra espera.",
      "safe += amount is three steps: read, add, write. If two threads read the same number, one of the sums is lost: a data race. A mutex is a door with a single key: who locks it goes in, the other waits."},
     {"Entre lock e unlock só há uma thread, então cada soma parte do valor certo. A ordem das somas ainda varia, mas o total não.",
      "Between lock and unlock there is only one thread, so each sum starts from the right value. The order of the sums still varies, but the total does not."},
     {"Some numa variável local e tranque uma vez só, no fim, para juntar ao cofre: menos espera na porta.",
      "Add in a local variable and lock only once, at the end, to join it to the safe: less waiting at the door."},
     SLIPS(cofre_slips), cofre_explain, true},
};
