#include <stdio.h>

#include "core/teaching_parts.h"

/* What R-07 knows about choosing the smallest and about buckets. */

/* Prints n values as the missions do. */
static void say(const int32_t *v, int n, char *out, size_t size)
{
    tell_spaced(v, n, out, size);
    tell_text(out, size, "\n");
}

static int copy_of(const MissionInput *in, int32_t v[MISSION_INPUTS])
{
    const int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        v[i] = in->v[1 + i];
    }
    return n;
}

/* --- selecao ------------------------------------------------------------------ */

typedef int (*Choice)(const int32_t *v, int a, int n);

/* teste.c, with somebody else's choice of the smallest. */
static void selection(const MissionInput *in, Choice choose, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = copy_of(in, v);
    for (int i = 0; i < n - 1; i++) {
        const int k = choose(v, i, n);
        const int32_t t = v[i];
        v[i] = v[k];
        v[k] = t;
    }
    say(v, n, out, size);
}

static int last_below_first(const int32_t *v, int a, int n)
{
    int at = a;
    for (int i = a + 1; i < n; i++) {
        at = v[i] < v[a] ? i : at;
    }
    return at;
}

static int never_moves(const int32_t *v, int a, int n)
{
    (void)v;
    (void)n;
    return a;
}

static int the_largest(const int32_t *v, int a, int n)
{
    int at = a;
    for (int i = a + 1; i < n; i++) {
        at = v[i] > v[at] ? i : at;
    }
    return at;
}

static int stops_early(const int32_t *v, int a, int n)
{
    int at = a;
    for (int i = a + 1; i < n - 1; i++) {
        at = v[i] < v[at] ? i : at;
    }
    return at;
}

/* What the starter does. */
OUTPUT(selecao_against_first)
{
    selection(in, last_below_first, out, size);
}

OUTPUT(selecao_same)
{
    selection(in, never_moves, out, size);
}

OUTPUT(selecao_largest)
{
    selection(in, the_largest, out, size);
}

OUTPUT(selecao_early)
{
    selection(in, stops_early, out, size);
}

static const Slip selecao_slips[] = {
    {selecao_against_first,
     {"Se dois são menores que v[a], qual fica?", "If two are smaller than v[a], which one stays?"},
     {"Fica o último menor que v[a], e não o menor de todos. Compare cada valor com v[onde].",
      "The last one smaller than v[a] stays, not the smallest of all. Compare each value with v[at]."}},
    {selecao_same,
     {"A função devolve uma posição ou um valor?", "Does the function return a position or a value?"},
     {"Nada mudou de lugar: a resposta foi sempre a. Quando achar um menor, guarde i.",
      "Nothing moved: the answer was always a. On finding a smaller one, keep i."}},
    {selecao_largest,
     {"Para que lado aponta o sinal?", "Which way does the sign point?"},
     {"Ficou do maior para o menor: a comparação está ao contrário.", "It went from largest to smallest: the comparison is the wrong way round."}},
    {selecao_early,
     {"Alguém olhou a última casa?", "Did anyone look at the last cell?"},
     {"O laço para antes de v[n - 1]. Use i < n.", "The loop stops before v[n - 1]. Use i < n."}},
};

static void selecao_explain(const MissionInput *in, char *out, size_t size)
{
    const int n = in->count - 1;
    int at = 0;
    for (int i = 1; i < n; i++) {
        at = in->v[1 + i] < in->v[1 + at] ? i : at;
    }
    snprintf(out, size, tell_english() ? "The first call must return %d: v[%d] = %d is the smallest of all."
                                       : "A primeira chamada deve devolver %d: v[%d] = %d é o menor de todos.",
             at, at, (int)in->v[1 + at]);
}

/* --- baldes ------------------------------------------------------------------- */

/* What the starter does: right bucket, order of arrival inside it. */
OUTPUT(baldes_unsorted)
{
    int32_t v[MISSION_INPUTS];
    int n = 0;
    for (int d = 0; d < 10; d++) {
        for (int i = 1; i < in->count; i++) {
            if (in->v[i] / 10 == d) {
                v[n++] = in->v[i];
            }
        }
    }
    say(v, n, out, size);
}

OUTPUT(baldes_same)
{
    int32_t v[MISSION_INPUTS];
    const int n = copy_of(in, v);
    say(v, n, out, size);
}

static const Slip baldes_slips[] = {
    {baldes_unsorted,
     {"Dentro do balde, quem vem primeiro?", "Inside the bucket, who comes first?"},
     {"As dezenas estão em ordem, mas em cada balde vale a ordem de chegada. Ao entrar, passe à frente dos maiores.",
      "The tens are in order, but inside each bucket it is the order of arrival. On entering, go ahead of the larger ones."}},
    {baldes_same,
     {"Os baldes voltaram para v?", "Did the buckets go back to v?"},
     {"v está como veio. Depois de encher, copie os baldes de volta, do 0 ao 9.",
      "v is as it came. After filling them, copy the buckets back, from 0 to 9."}},
};

static void baldes_explain(const MissionInput *in, char *out, size_t size)
{
    for (int i = 1; i < in->count; i++) {
        for (int k = i + 1; k < in->count; k++) {
            if (in->v[i] / 10 == in->v[k] / 10 && in->v[i] > in->v[k]) {
                snprintf(out, size, tell_english() ? "%d and %d go to bucket %d. %d arrives later, but must come out first."
                                                   : "%d e %d vão para o balde %d. O %d chega depois, mas deve sair antes.",
                         (int)in->v[i], (int)in->v[k], (int)(in->v[i] / 10), (int)in->v[k]);
                return;
            }
        }
    }
    snprintf(out, size, tell_english() ? "No bucket gets two values out of order: v[0] = %d goes to bucket %d."
                                       : "Nenhum balde recebe dois fora de ordem: v[0] = %d vai para o balde %d.",
             (int)in->v[1], (int)(in->v[1] / 10));
}

/* --- the texts ---------------------------------------------------------------- */

const Teaching sort_teachings[SORT_TEACHINGS] = {
    {"selecao",
     {"Seleção (selection sort): procure o menor do que falta, troque com a primeira casa que falta e repita dali. Guarde a posição do menor, e não só o valor, porque é ela que a troca usa.",
      "Selection sort: look for the smallest of what is left, swap it with the first cell left and repeat from there. Keep the position of the smallest, not only the value, as the swap uses it."},
     {"Invariante de menor: v[onde] é o menor entre v[a] e v[i - 1]. De teste.c: v[0] até v[i - 1] já são os menores, em ordem.",
      "Invariant of menor: v[at] is the smallest from v[a] to v[i - 1]. Of teste.c: v[0] to v[i - 1] are already the smallest, in order."},
     {"A bolha compara o mesmo, mas troca muito. Aqui há no máximo n - 1 trocas: bom quando mover custa caro.",
      "Bubble sort compares as much, but swaps a lot. Here there are at most n - 1 swaps: good when moving is dear."},
     SLIPS(selecao_slips), selecao_explain, true},
    {"baldes",
     {"Baldes (bucket sort): se os valores se espalham por uma faixa conhecida, divida a faixa em partes e jogue cada um na sua. Cada balde fica com poucos, e ordenar poucos é barato.",
      "Bucket sort: if the values spread over a known range, split the range into parts and throw each one in its own. Each bucket gets a few, and sorting a few is cheap."},
     {"Todo valor do balde 2 é menor que todo valor do 3. Então basta cada balde estar em ordem para que a junção também esteja.",
      "Every value of bucket 2 is smaller than every value of 3. So it is enough for each bucket to be in order for the joining to be too."},
     {"Se todos caírem no mesmo balde, vira inserção comum: n x n. Com valores iguais de sobra, conte: gavetas.",
      "If all fall in one bucket, it becomes plain insertion: n x n. With plenty of equal values, count: gavetas."},
     SLIPS(baldes_slips), baldes_explain, true},
};
