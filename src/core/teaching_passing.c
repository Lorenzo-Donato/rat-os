/* What R-07 knows about what a function receives. */
#include <stdio.h>

#include "core/teaching_parts.h"

/* --- valor --------------------------------------------------------------------- */

static void valor_print(int energy, char *out, size_t size) { snprintf(out, size, "Energia: %d\n", energy); }

OUTPUT(valor_copy) { valor_print(in->v[0], out, size); }
OUTPUT(valor_negative)
{
    int energy = in->v[0];
    for (int i = 2; i < in->count; i++) {
        energy -= in->v[i];
    }
    valor_print(energy, out, size);
}

static const Slip valor_slips[] = {
    {valor_copy,
     {"A função devolve um número. Em que linha da main ele é guardado?", "The function returns a number. On which line of main is it kept?"},
     {"A energia da main não mudou: a função mexeu na cópia dela. Guarde o que ela devolve em energia.",
      "main's energy did not change: the function touched its own copy. Keep what it returns in energy."}},
    {valor_negative,
     {"Quanta energia sobra se o custo é maior que ela?", "How much energy is left if the cost is larger?"},
     {"A energia ficou negativa. Quando o custo passa do que há, sobra 0.", "The energy went negative. When the cost is more than there is, 0 is left."}},
};

static void valor_explain(const MissionInput *in, char *out, size_t size)
{
    int energy = in->v[0];
    snprintf(out, size, tell_english() ? "It starts with %d." : "Começa com %d.", energy);
    if (in->count > 2) {
        energy = energy > in->v[2] ? energy - in->v[2] : 0;
        tell_int(out, size, tell_english() ? " The first cost is " : " O primeiro custo é ", (int)in->v[2]);
        tell_int(out, size, tell_english() ? " and leaves " : " e deixa ", energy);
        tell_text(out, size, tell_english() ? ". The next one starts from there." : ". O próximo parte daí.");
    }
}

/* --- formas -------------------------------------------------------------------- */

static void formas_print(const MissionInput *in, bool ate, bool split, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = in->count - 2;
    for (int i = 0; i < n; i++) {
        v[i] = split ? in->v[2 + i] / 2 : in->v[2 + i];
    }
    const int hunger = in->v[0];
    const int used = snprintf(out, size, "prova=%d fome=%d\nfome=%d\n", hunger + 1, hunger, hunger - ate);
    tell_spaced(v, n, out + used, size - (size_t)used);
}

OUTPUT(formas_copies) { formas_print(in, false, false, out, size); }
OUTPUT(formas_not_eaten) { formas_print(in, false, true, out, size); }
OUTPUT(formas_not_split) { formas_print(in, true, false, out, size); }

static const Slip formas_slips[] = {
    {formas_copies,
     {"Em come, x é um endereço. x - 1 é uma fome menor ou outro lugar?", "In come, x is an address. Is x - 1 a smaller hunger or another place?"},
     {"come andou com o endereço, e reparte dividiu uma cópia de cada casa. Escreva em *x e em v[i].",
      "come moved the address, and reparte divided a copy of each cell. Write to *x and to v[i]."}},
    {formas_not_eaten,
     {"Que linha de come escreve no lugar onde fome mora?", "Which line of come writes to the place where fome lives?"},
     {"O vetor está certo, mas a fome não diminuiu. x é o endereço, e *x é a fome de quem chamou.",
      "The array is right, but the hunger did not go down. x is the address, and *x is the caller's hunger."}},
    {formas_not_split,
     {"parte é uma casa do vetor ou uma cópia dela?", "Is part a cell of the array or a copy of it?"},
     {"A fome está certa, mas o vetor não mudou. Escreva em v[i]: v já é o endereço do vetor de quem chamou.",
      "The hunger is right, but the array did not change. Write to v[i]: v already is the address of the caller's array."}},
};

static void formas_explain(const MissionInput *in, char *out, size_t size)
{
    const int hunger = in->v[0];
    snprintf(out, size, tell_english() ? "prova returns %d and fome stays %d. come leaves %d there. The first cell goes from %d to %d."
                                       : "prova devolve %d e fome continua %d. come deixa %d lá. A primeira casa vai de %d para %d.",
             hunger + 1, hunger, hunger - 1, (int)in->v[2], (int)in->v[2] / 2);
}

/* --- seta ---------------------------------------------------------------------- */

/* sign 1: the largest; -1: the smallest. last: in a tie, the last one. */
static int seta_of(const MissionInput *in, int sign, bool last)
{
    int best = 0;
    for (int i = 1; i < in->count - 1; i++) {
        const int by = sign * (in->v[1 + i] - in->v[1 + best]);
        best = by > 0 || (last && by == 0) ? i : best;
    }
    return best;
}

static void seta_print(const MissionInput *in, int at, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        v[i] = i == at ? 0 : in->v[1 + i];
    }
    const int used = snprintf(out, size, "casa=%d valor=%d\n", at, (int)in->v[1 + at]);
    tell_spaced(v, n, out + used, size - (size_t)used);
}

OUTPUT(seta_still) { seta_print(in, 0, out, size); }
OUTPUT(seta_last) { seta_print(in, seta_of(in, 1, true), out, size); }
OUTPUT(seta_smallest) { seta_print(in, seta_of(in, -1, false), out, size); }
OUTPUT(seta_value) /* **onde = *maior: over the first cell */
{
    int32_t v[MISSION_INPUTS];
    const int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        v[i] = i == 0 ? 0 : in->v[1 + i];
    }
    const int used = snprintf(out, size, "casa=0 valor=%d\n", (int)in->v[1 + seta_of(in, 1, false)]);
    tell_spaced(v, n, out + used, size - (size_t)used);
}

static const Slip seta_slips[] = {
    {seta_still,
     {"onde = ... muda o ponteiro de quem: o seu ou o de quem chamou?", "onde = ... changes whose pointer: yours or the caller's?"},
     {"A seta não saiu da primeira casa. onde é uma cópia do endereço dela; quem muda a seta é *onde = maior.",
      "The arrow never left the first cell. onde is a copy of its address; what moves the arrow is *onde = largest."}},
    {seta_value,
     {"**onde é uma seta ou o que mora na ponta dela?", "Is **onde an arrow, or what lives at its tip?"},
     {"O maior valor foi escrito por cima da primeira casa. Com um asterisco só, *onde é a seta, e ela pode mudar de alvo.",
      "The largest value was written over the first cell. With a single star, *onde is the arrow, and it can change targets."}},
    {seta_last,
     {"Se dois valores empatam, qual deles vem primeiro?", "If two values tie, which one comes first?"},
     {"No empate, ficou o último. Troque só quando o novo é maior, com >, e não >=.",
      "In a tie, the last one stayed. Change only when the new one is larger, with > and not >=."}},
    {seta_smallest,
     {"A comparação procura o maior ou o menor?", "Does the comparison look for the largest or the smallest?"},
     {"A seta foi parar no menor valor: a comparação está ao contrário.", "The arrow ended up at the smallest value: the comparison is backwards."}},
};

static void seta_explain(const MissionInput *in, char *out, size_t size)
{
    const int at = seta_of(in, 1, false);
    snprintf(out, size, "%s", tell_english() ? "In " : "Em ");
    tell_values(out, size, LIST(in));
    tell_int(out, size, tell_english() ? ", the largest is " : ", o maior é ", (int)in->v[1 + at]);
    tell_int(out, size, tell_english() ? ", in cell " : ", na casa ", at);
    tell_text(out, size, tell_english() ? ". The arrow must stop there." : ". A seta deve parar ali.");
}

/* --- cresce --------------------------------------------------------------------- */

OUTPUT(cresce_nothing)
{
    (void)in;
    snprintf(out, size, "n=0 cabem=sim\n\n");
}

static const Slip cresce_slips[] = {
    {cresce_nothing,
     {"n é o contador ou o endereço dele?", "Is n the counter, or its address?"},
     {"O contador continua em 0. n++ anda com o ponteiro n, que é só seu. Para somar no contador de quem chamou, (*n)++.",
      "The counter is still 0. n++ moves the pointer n, which is only yours. To add to the caller's counter, (*n)++."}},
};

static void cresce_explain(const MissionInput *in, char *out, size_t size)
{
    const int n = in->count - 1;
    if (n == 0) {
        snprintf(out, size, "%s", tell_english() ? "Nothing arrives: guarda is never called and n stays 0." : "Nada chega: guarda não é chamada e n fica em 0.");
        return;
    }
    snprintf(out, size, tell_english() ? "%d value(s) arrive, one per call: " : "Chegam %d valor(es), um por chamada: ", n);
    tell_values(out, size, LIST(in));
    tell_text(out, size, tell_english() ? ". The first one finds *v at NULL and *cabem at 0." : ". O primeiro encontra *v em NULL e *cabem em 0.");
}

const Teaching passing_teachings[PASSING_TEACHINGS] = {
    {"valor",
     {"Passar por valor: a função recebe uma cópia do número. Ela pode mudar a cópia à vontade, e a variável de quem chamou nem fica sabendo. A resposta volta pelo return, e quem chamou decide onde guardá-la.",
      "Passing by value: the function gets a copy of the number. It may change the copy at will, and the caller's variable never hears of it. The answer comes back through return, and the caller decides where to keep it."},
     {"energia = gasta(energia, custo) manda uma cópia, recebe outro número e o guarda. São duas variáveis com o mesmo nome, uma em cada função.",
      "energy = spend(energy, cost) sends a copy, gets another number and keeps it. They are two variables with the same name, one in each function."},
     {"Sem função: a conta direto no laço. Ou entregar o endereço da variável, que é o assunto do ato 5.",
      "With no function: the sum right in the loop. Or handing over the variable's address, which is what act 5 is about."},
     SLIPS(valor_slips), valor_explain, false},
    {"formas",
     {"Em C, todo parâmetro é uma cópia. Por valor, copia-se o número. Por endereço, copia-se o &x, e *x alcança o original. \"Por referência\" é como outras linguagens, como C++, chamam um apelido para a variável; C não tem isso, e faz o mesmo papel com o endereço.",
      "In C, every parameter is a copy. By value, the number is copied. By address, &x is copied, and *x reaches the original. \"By reference\" is what other languages, such as C++, call a nickname for the variable; C has no such thing, and does the same job with the address."},
     {"prova mexeu na cópia e devolveu. come e reparte receberam endereços: a cópia do endereço leva ao mesmo lugar que o original.",
      "prova touched its copy and returned it. come and reparte got addresses: a copy of an address leads to the same place as the original."},
     {"reparte pode andar com o próprio v: *v = *v / 2; v++; A seta de quem chamou não sai do lugar, porque v também é cópia.",
      "reparte may walk with v itself: *v = *v / 2; v++; The caller's array does not move, because v is a copy too."},
     SLIPS(formas_slips), formas_explain, false},
    {"seta",
     {"Para mudar um int de quem chamou, a função recebe int *. Para mudar um int * de quem chamou, recebe int **: a regra é a mesma, com um asterisco a mais. onde é a cópia, *onde é a seta de lá, **onde é o valor na ponta dela.",
      "To change the caller's int, a function gets an int *. To change the caller's int *, it gets an int **: it is the same rule, with one more star. onde is the copy, *onde is the arrow there, **onde is the value at its tip."},
     {"*onde = maior escreveu na variável seta da main. Por isso, quando a função acabou, a seta já estava no lugar novo.",
      "*onde = largest wrote to main's variable seta. That is why, when the function ended, the arrow was already in its new place."},
     {"Devolver o ponteiro: int *aponta(int *v, int n). Com uma resposta só, é mais simples de ler. O int ** serve quando já há outra coisa no return.",
      "Returning the pointer: int *aponta(int *v, int n). With a single answer, it is easier to read. The int ** is for when return is already taken."},
     SLIPS(seta_slips), seta_explain, false},
    {"cresce",
     {"guarda muda três coisas de quem chamou: o endereço do bloco, a contagem e a capacidade. Por isso recebe o endereço de cada uma, e x vem por valor. realloc pode mudar o bloco de lugar: o endereço novo vai para *v.",
      "guarda changes three things of the caller's: the block's address, the count and the capacity. So it gets the address of each, and x comes by value. realloc may move the block: the new address goes into *v."},
     {"Invariante: *n nunca passa de *cabem, e as casas de 0 até *n - 1 têm os valores na ordem em que chegaram. Dobrar o tamanho evita um realloc por valor.",
      "Invariant: *n is never more than *cabem, and the cells from 0 to *n - 1 hold the values in the order they came. Doubling the size avoids a realloc per value."},
     {"Juntar os três numa struct e passar só o endereço dela: guarda(&estoque, x). É o que se faz quando eles andam sempre juntos.",
      "Putting the three in a struct and passing only its address: guarda(&stock, x). That is what one does when they always go together."},
     SLIPS(cresce_slips), cresce_explain, false},
};
