#include <stdio.h>
#include <string.h>

#include "core/teaching_parts.h"

/* What R-07 knows about Act 9: sorting, and not doing a sum twice. */

#define EVERY MISSION_INPUTS

/* Insertion among those gap apart, each going back at most so many times.
 * sign -1 sorts from the largest. */
static void fit(int32_t *v, int n, int gap, int jumps, int sign)
{
    for (int i = gap; i < n; i++) {
        int k = i;
        for (int j = 0; j < jumps && k >= gap && v[k - gap] * sign > v[k] * sign; j++) {
            int32_t t = v[k];
            v[k] = v[k - gap];
            v[k - gap] = t;
            k -= gap;
        }
    }
}

static int values(const MissionInput *in, int32_t *v)
{
    memcpy(v, in->v + 1, sizeof v[0] * (size_t)(in->count - 1));
    return in->count - 1;
}

static void in_order(const MissionInput *in, int from, int to, int jumps, int sign, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    if (n - from - to > 0) {
        fit(v + from, n - from - to, 1, jumps, sign);
    }
    tell_spaced(v, n, out, size);
}

OUTPUT(one_step) { in_order(in, 0, 0, 1, 1, out, size); }
OUTPUT(not_first) { in_order(in, 1, 0, EVERY, 1, out, size); }
OUTPUT(not_last) { in_order(in, 0, 1, EVERY, 1, out, size); }
OUTPUT(downwards) { in_order(in, 0, 0, EVERY, -1, out, size); }

#define DOWNWARDS                                                                                                   \
    {downwards,                                                                                                      \
     {"O menor deveria ficar em v[0] ou no fim?", "Should the smallest be at v[0] or at the end?"},                  \
     {"Saiu do maior para o menor: a comparação está virada.", "It came out from largest to smallest: the comparison is reversed."}}

/* "Chegam 3, 1, 2. Em ordem: 1, 2, 3." after what the mission says of it. */
static void arriving(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    snprintf(out, size, "%s", tell_english() ? "Arriving as " : "Chegam ");
    tell_values(out, size, v, n);
}

static void ending(const int32_t *v, int n, char *out, size_t size)
{
    tell_text(out, size, tell_english() ? ". In order: " : ". Em ordem: ");
    tell_values(out, size, v, n);
    tell_text(out, size, ".");
}

/* --- bolha -------------------------------------------------------------------- */

/* One pass: the largest rides to the end. */
static int pass(int32_t *v, int n)
{
    int swaps = 0;
    for (int i = 0; i + 1 < n; i++) {
        if (v[i] > v[i + 1]) {
            int32_t t = v[i];
            v[i] = v[i + 1];
            v[i + 1] = t;
            swaps++;
        }
    }
    return swaps;
}

OUTPUT(bolha_once)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    pass(v, n);
    tell_spaced(v, n, out, size);
}

static const Slip bolha_slips[] = {
    {bolha_once,
     {"Quantas passadas foram feitas? Como teste.c sabe que falta outra?", "How many passes were made? How does teste.c know another is needed?"},
     {"Só houve uma passada: a função devolveu 0, e 0 quer dizer que não sobrou troca. Conte cada uma: trocas++.",
      "There was a single pass: the function returned 0, and 0 means no swap was left. Count each one: trocas++."}},
    {not_last,
     {"O último par chega a ser comparado?", "Is the last pair ever compared?"},
     {"O último valor nunca se mexe. O último par é v[n - 2] e v[n - 1]: i vai até n - 2, com i < n - 1.",
      "The last value never moves. The last pair is v[n - 2] and v[n - 1]: i goes up to n - 2, with i < n - 1."}},
    DOWNWARDS,
};

static void bolha_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    const int swaps = pass(v, n);
    arriving(in, out, size);
    tell_int(out, size, tell_english() ? ". The first pass makes this many swaps: " : ". A primeira passada faz esta quantidade de trocas: ", swaps);
    tell_text(out, size, tell_english() ? ", and leaves " : ", e deixa ");
    tell_values(out, size, v, n);
    fit(v, n, 1, EVERY, 1);
    ending(v, n, out, size);
}

/* --- encaixe ------------------------------------------------------------------ */

static const Slip encaixe_slips[] = {
    {one_step,
     {"Quantas casas para trás uma peça pode precisar andar?", "How many cells back may a part need to go?"},
     {"Cada peça só andou uma casa. Repita enquanto o vizinho da esquerda for maior: while no lugar do if.",
      "Each part went back a single cell. Repeat while the left neighbour is larger: while in place of the if."}},
    {not_first,
     {"Alguém consegue chegar a v[0]?", "Can anyone get to v[0]?"},
     {"v[0] nunca muda. O laço para cedo: deve ir enquanto i > 0, e não i > 1.", "v[0] never changes. The loop stops early: it must go on while i > 0, not i > 1."}},
    DOWNWARDS,
};

/* The first part that has someone larger before it. */
static void encaixe_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    arriving(in, out, size);
    for (int i = 1; i < n; i++) {
        if (v[i - 1] > v[i]) {
            int back = 0;
            while (back < i && v[i - back - 1] > v[i]) {
                back++;
            }
            tell_int(out, size, tell_english() ? ". The first to move is " : ". O primeiro a se mexer é o ", (int)v[i]);
            tell_int(out, size, tell_english() ? ": cells to the left, " : ": casas para a esquerda, ", back);
            break;
        }
    }
    fit(v, n, 1, EVERY, 1);
    ending(v, n, out, size);
}

/* --- salto -------------------------------------------------------------------- */

static void leaps(const MissionInput *in, int gap, int jumps, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    fit(v, n, gap, jumps, 1);
    tell_spaced(v, n, out, size);
    tell_text(out, size, "\n");
    fit(v, n, 1, jumps, 1);
    const size_t used = strlen(out);
    tell_spaced(v, n, out + used, size - used);
}

OUTPUT(salto_once) { leaps(in, 3, 1, out, size); }
OUTPUT(salto_ignored) { leaps(in, 1, EVERY, out, size); }
OUTPUT(salto_two) { leaps(in, 2, EVERY, out, size); }

static const Slip salto_slips[] = {
    {salto_once,
     {"Depois de um salto para trás, ainda pode haver alguém maior antes?", "After one leap back, can there still be someone larger before?"},
     {"Cada valor deu um salto só. Repita enquanto v[k - salto] for maior que x: while no lugar do if.",
      "Each value made a single leap. Repeat while v[k - salto] is larger than x: while in place of the if."}},
    {salto_ignored,
     {"Com salto 3, quem é comparado com v[5]?", "With salto 3, who is v[5] compared with?"},
     {"A primeira linha já saiu toda em ordem: a comparação foi entre vizinhos. Com salto 3, v[5] olha v[2].",
      "The first line came out fully in order: neighbours were compared. With salto 3, v[5] looks at v[2]."}},
    {salto_two,
     {"De onde vem o tamanho do salto?", "Where does the size of the leap come from?"},
     {"O salto foi sempre de 2. Use o parâmetro salto, que muda a cada chamada.", "The leap was always 2. Use the parameter salto, which changes on each call."}},
};

static void salto_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    arriving(in, out, size);
    fit(v, n, 3, EVERY, 1);
    tell_text(out, size, tell_english() ? ". With leaps of 3: " : ". Com saltos de 3: ");
    tell_values(out, size, v, n);
    fit(v, n, 1, EVERY, 1);
    ending(v, n, out, size);
}

/* --- intercala ---------------------------------------------------------------- */

typedef struct {
    const int32_t *a, *b;
    int n, m;
} Lines;

static Lines lines_of(const MissionInput *in)
{
    const int n = (int)in->v[0];
    return (Lines){.a = in->v + 1, .n = n, .b = in->v + n + 2, .m = (int)in->v[n + 1]};
}

/* Joins while both have someone; then, if asked, what is left. */
static int join(const Lines *l, bool rest, int32_t *v)
{
    int i = 0;
    int j = 0;
    memset(v, 0, sizeof v[0] * MISSION_INPUTS);
    while ((i < l->n && j < l->m) || (rest && (i < l->n || j < l->m))) {
        const bool first = j >= l->m || (i < l->n && l->a[i] <= l->b[j]);
        v[i + j] = first ? l->a[i] : l->b[j];
        first ? i++ : j++;
    }
    return i + j;
}

OUTPUT(intercala_rest)
{
    int32_t v[MISSION_INPUTS];
    const Lines l = lines_of(in);
    join(&l, false, v);
    tell_spaced(v, l.n + l.m, out, size);
}

OUTPUT(intercala_behind)
{
    const Lines l = lines_of(in);
    tell_spaced(l.a, l.n, out, size);
    const size_t used = strlen(out);
    tell_spaced(l.b, l.m, out + used, size - used);
}

static const Slip intercala_slips[] = {
    {intercala_rest,
     {"O laço para quando uma fila acaba. O que havia na outra?", "The loop stops when one line runs out. What was in the other?"},
     {"Os zeros do fim são casas que ninguém preencheu. Copie o que sobrou de a, e depois o que sobrou de b.",
      "The zeros at the end are cells nobody filled. Copy what is left of a, and then what is left of b."}},
    {intercala_behind,
     {"b inteiro vem mesmo depois de a?", "Does all of b really come after a?"},
     {"As filas foram coladas uma atrás da outra. Compare a frente das duas, e copie a menor.",
      "The lines were glued one behind the other. Compare the front of both, and copy the smaller."}},
};

static void intercala_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const Lines l = lines_of(in);
    const int n = join(&l, true, v);
    snprintf(out, size, "a: ");
    tell_values(out, size, l.a, l.n);
    tell_text(out, size, ". b: ");
    tell_values(out, size, l.b, l.m);
    ending(v, n, out, size);
}

/* --- pivo --------------------------------------------------------------------- */

/* Quicksort by the last one. placed: the pivot goes to its place, and
 * told: the place told is the right one. */
static void quick(int32_t *v, int a, int b, bool placed, bool told)
{
    if (a >= b) {
        return;
    }
    int at = a;
    for (int i = a; i < b; i++) {
        if (v[i] < v[b]) {
            int32_t t = v[i];
            v[i] = v[at];
            v[at++] = t;
        }
    }
    if (placed) {
        int32_t t = v[at];
        v[at] = v[b];
        v[b] = t;
    }
    const int p = told ? at : b;
    quick(v, a, p - 1, placed, told);
    quick(v, p + 1, b, placed, told);
}

static void quicked(const MissionInput *in, bool placed, bool told, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    quick(v, 0, n - 1, placed, told);
    tell_spaced(v, n, out, size);
}

OUTPUT(pivo_left) { quicked(in, false, true, out, size); }
OUTPUT(pivo_told) { quicked(in, true, false, out, size); }

static const Slip pivo_slips[] = {
    {pivo_left,
     {"Quem está em v[lugar] quando a função termina?", "Who is at v[lugar] when the function ends?"},
     {"O pivô ficou no fim, longe do lugar devolvido. Antes do return, troque v[lugar] com v[b].",
      "The pivot stayed at the end, far from the place returned. Before the return, swap v[lugar] with v[b]."}},
    {pivo_told,
     {"Onde o pivô ficou depois da troca?", "Where did the pivot end up after the swap?"},
     {"A função devolve b, mas o pivô saiu de lá. Devolva lugar: é o que teste.c usa para dividir.",
      "The function returns b, but the pivot left it. Return lugar: it is what teste.c splits by."}},
    DOWNWARDS,
};

static void pivo_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    int smaller = 0;
    for (int i = 0; i < n - 1; i++) {
        smaller += v[i] < v[n - 1];
    }
    arriving(in, out, size);
    tell_int(out, size, tell_english() ? ". The pivot is " : ". O pivô é ", (int)v[n - 1]);
    tell_int(out, size, tell_english() ? ", and its place is v[" : ", e o lugar dele é v[", smaller);
    tell_text(out, size, "]");
    fit(v, n, 1, EVERY, 1);
    ending(v, n, out, size);
}

/* --- gavetas ------------------------------------------------------------------ */

static void drawers(const MissionInput *in, int from, int to, int most, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    int count[10] = {0};
    for (int i = 0; i < n; i++) {
        count[v[i]]++;
    }
    int end = 0;
    for (int x = from; x <= to; x++) {
        for (int k = 0; k < count[x] && k < most; k++) {
            v[end++] = x;
        }
    }
    tell_spaced(v, n, out, size);
}

OUTPUT(gavetas_once) { drawers(in, 0, 9, 1, out, size); }
OUTPUT(gavetas_zero) { drawers(in, 1, 9, EVERY, out, size); }
OUTPUT(gavetas_nine) { drawers(in, 0, 8, EVERY, out, size); }

static const Slip gavetas_slips[] = {
    {gavetas_once,
     {"Se há três valores 7, quantos 7 foram escritos de volta?", "If there are three 7s, how many 7s were written back?"},
     {"Cada valor voltou uma vez só, e o fim do vetor ficou como estava. Escreva enquanto a gaveta não estiver vazia.",
      "Each value came back only once, and the end of the array stayed as it was. Write while the drawer is not empty."}},
    {gavetas_zero,
     {"E quem vale 0?", "And those that are 0?"},
     {"Os zeros sumiram: a primeira gaveta é quantas[0]. Comece x em 0.", "The zeros vanished: the first drawer is quantas[0]. Start x at 0."}},
    {gavetas_nine,
     {"Quantas gavetas há, de 0 a 9?", "How many drawers are there, from 0 to 9?"},
     {"A gaveta do 9 não foi lida. São 10 gavetas: x < 10.", "The drawer of the 9 was not read. There are 10 drawers: x < 10."}},
    DOWNWARDS,
};

static void gavetas_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = values(in, v);
    int same = 0;
    fit(v, n, 1, EVERY, 1);
    for (int i = 0; i < n; i++) {
        same += v[i] == v[0];
    }
    arriving(in, out, size);
    tell_int(out, size, tell_english() ? ". The first drawer in use is the one of the " : ". A primeira gaveta usada é a do ", (int)v[0]);
    tell_int(out, size, tell_english() ? ", holding " : ", com ", same);
    ending(v, n, out, size);
}

/* --- degraus ------------------------------------------------------------------ */

/* Ways up with leaps up to so long; below what one step below the floor
 * counts as. */
static int ways(int n, int leap, int ground, int below)
{
    int known[40] = {0};
    for (int i = 0; i <= n; i++) {
        known[i] = i == 0 ? ground : i == 1 ? 1 : 0;
        for (int k = 1; k <= leap && i > 1; k++) {
            known[i] += i - k >= 0 ? known[i - k] : below;
        }
    }
    return known[n];
}

static void say_ways(int n, char *out, size_t size) { snprintf(out, size, "Jeitos: %d\n", n); }

OUTPUT(degraus_two) { say_ways(ways((int)in->v[0], 2, 1, 0), out, size); }
OUTPUT(degraus_below) { say_ways(ways((int)in->v[0], 3, 1, 1), out, size); }
OUTPUT(degraus_ground) { say_ways(ways((int)in->v[0], 3, 0, 0), out, size); }

static const Slip degraus_slips[] = {
    {degraus_two,
     {"De quais degraus se chega ao último com um pulo só?", "From which steps is the last one a single leap away?"},
     {"Só os pulos de 1 e de 2 entraram. Some também caminhos(n - 3).", "Only the leaps of 1 and 2 were counted. Add caminhos(n - 3) too."}},
    {degraus_below,
     {"Quanto vale caminhos(-1)?", "What is caminhos(-1)?"},
     {"Um pulo para baixo do chão contou como um jeito. Para n negativo, devolva 0.", "A leap to below the floor counted as a way. For a negative n, return 0."}},
    {degraus_ground,
     {"De quantos jeitos se fica parado no chão?", "In how many ways does one stay on the floor?"},
     {"caminhos(0) deve ser 1: já chegou, e há um jeito de não pular.", "caminhos(0) must be 1: it is already there, and there is one way of not leaping."}},
};

static void degraus_explain(const MissionInput *in, char *out, size_t size)
{
    const int n = (int)in->v[0];
    snprintf(out, size, tell_english() ? "The last leap starts at step %d, %d or %d. Adding the ways to each: %d + %d + %d."
                                       : "O último pulo sai do degrau %d, %d ou %d. Somando os jeitos de cada um: %d + %d + %d.",
             n - 1, n - 2, n - 3, ways(n - 1, 3, 1, 0), n >= 2 ? ways(n - 2, 3, 1, 0) : 0, n >= 3 ? ways(n - 3, 3, 1, 0) : 0);
}

/* --- the table ---------------------------------------------------------------- */

const Teaching algorithm_teachings[ALGORITHM_TEACHINGS] = {
    {"bolha",
     {"Uma passada compara vizinhos, e o maior de todos sobe até o fim, como bolha. "
      "Repetir até nenhuma troca acontecer ordena tudo. "
      "Para isso, a função precisa contar o que fez.",
      "A pass compares neighbours, and the largest of all rises to the end, like a bubble. "
      "Repeating until no swap happens sorts everything. "
      "For that, the function has to count what it did."},
     {"Cada passada põe ao menos mais um no lugar. Zero trocas quer dizer que nenhum par vizinho está fora de ordem: então a lista toda está em ordem.",
      "Each pass puts at least one more in place. Zero swaps means no neighbouring pair is out of order: then the whole list is in order."},
     {"Quase em ordem, a bolha acaba em duas passadas. Ao contrário, é a mais lenta de todas. Passar de volta, do fim para o começo, ajuda os pequenos.",
      "Nearly in order, bubble ends in two passes. Reversed, it is the slowest of all. Passing back, from the end to the start, helps the small ones."},
     SLIPS(bolha_slips), bolha_explain, true},
    {"encaixe",
     {"É como arrumar cartas na mão: a parte da esquerda já está em ordem. "
      "Guarde a peça nova em x, empurre para a direita quem é maior, e solte x no buraco.",
      "It is like sorting cards in your hand: the left part is already in order. "
      "Keep the new part in x, push to the right whoever is larger, and drop x in the gap."},
     {"Antes de cada chamada, v[0..i - 1] está em ordem; depois, v[0..i] está. Com i = n - 1, o vetor todo.",
      "Before each call, v[0..i - 1] is in order; after it, v[0..i] is. With i = n - 1, the whole array."},
     {"Seleção faz o contrário: procura o menor do que falta e o põe no fim da parte pronta. Troca pouco, mas compara sempre tudo.",
      "Selection does the opposite: it looks for the smallest of what is left and puts it after the ready part. It swaps little, but always compares everything."},
     SLIPS(encaixe_slips), encaixe_explain, true},
    {"salto",
     {"Na inserção, um valor pequeno no fim anda casa por casa. "
      "O método de Shell o leva em saltos longos primeiro, e termina com salto 1, quando quase tudo já está perto do lugar.",
      "In insertion, a small value at the end moves cell by cell. "
      "Shell's method takes it in long leaps first, and ends with leaps of 1, when nearly everything is close to its place."},
     {"Com salto 1 é a inserção de sempre, que ordena qualquer vetor. Os saltos grandes só deixam menos trabalho para ela.",
      "With leaps of 1 it is plain insertion, which sorts any array. The long leaps only leave less work for it."},
     {"Escolha os saltos pelo tamanho: 1, 4, 13, 40... O maior deles deve ser menor que n.",
      "Pick the leaps by the size: 1, 4, 13, 40... The largest of them must be smaller than n."},
     SLIPS(salto_slips), salto_explain, true},
    {"intercala",
     {"O menor de todos está na frente de a ou na frente de b. "
      "Copie o menor dos dois e ande nessa fila. Quando uma acaba, o resto da outra já está em ordem.",
      "The smallest of all is at the front of a or at the front of b. "
      "Copy the smaller and move on in that line. When one runs out, the rest of the other is already in order."},
     {"v[0..i + j - 1] tem sempre os i + j menores, em ordem. No fim, i + j é n + m. O bloco sobrevive ao return porque veio de malloc.",
      "v[0..i + j - 1] always holds the i + j smallest, in order. At the end, i + j is n + m. The block outlives the return because it came from malloc."},
     {"O merge sort usa isto: divide o vetor ao meio, ordena cada metade do mesmo jeito e intercala. Gasta o mesmo em qualquer ordem, mas pede memória.",
      "Merge sort uses this: it splits the array in half, sorts each half the same way and merges. It costs the same in any order, but asks for memory."},
     SLIPS(intercala_slips), intercala_explain, true},
    {"pivo",
     {"Escolha um valor, o pivô. Ponha os menores de um lado e os outros do outro: o pivô já está no lugar final. "
      "Faça o mesmo em cada lado, até não sobrar ninguém.",
      "Pick a value, the pivot. Put the smaller ones on one side and the others on the other: the pivot is already in its final place. "
      "Do the same on each side, until no one is left."},
     {"v[a..lugar - 1] só tem valores menores que o pivô. Trocado com v[lugar], ele fica entre os dois grupos e nunca mais se mexe.",
      "v[a..lugar - 1] only holds values smaller than the pivot. Swapped with v[lugar], it stands between the two groups and never moves again."},
     {"Com a lista já em ordem, o último é sempre o maior, e um lado fica vazio: é o pior caso. Usar o do meio como pivô evita isso.",
      "With the list already in order, the last is always the largest, and one side is empty: the worst case. Using the middle one as the pivot avoids it."},
     SLIPS(pivo_slips), pivo_explain, true},
    {"gavetas",
     {"Com poucos valores possíveis, não é preciso comparar ninguém. "
      "Uma gaveta por valor, contando quantos há. Depois, é só escrever as gavetas em ordem.",
      "With few possible values, there is no need to compare anyone. "
      "One drawer per value, counting how many there are. Then just write the drawers in order."},
     {"As gavetas somam n. Escrevendo cada uma até esvaziar, fim termina em n, e x só cresce: por isso sai em ordem.",
      "The drawers add up to n. Writing each until it is empty, fim ends at n, and x only grows: that is why it comes out in order."},
     {"Se os valores vão até 99, use baldes: 10 gavetas, uma por dezena, e o encaixe dentro de cada uma.",
      "If the values go up to 99, use buckets: 10 drawers, one per ten, and insertion inside each."},
     SLIPS(gavetas_slips), gavetas_explain, true},
    {"degraus",
     {"O último pulo foi de 1, de 2 ou de 3: some os jeitos de chegar a cada um desses degraus. "
      "A mesma conta volta muitas vezes. Guardar a resposta na primeira vez se chama memoização.",
      "The last leap was of 1, 2 or 3: add the ways to reach each of those steps. "
      "The same sum comes back many times. Keeping the answer the first time is called memoization."},
     {"Cada degrau é calculado uma vez só e depois lido da tabela: 30 contas no lugar de milhões. 0 serve de \"não sei\" porque nenhuma resposta é 0.",
      "Each step is worked out only once and then read from the table: 30 sums in place of millions. 0 can mean \"unknown\" because no answer is 0."},
     {"Dá para preencher a tabela de baixo para cima com um for, sem recursão. E como só os três últimos importam, três variáveis bastam.",
      "The table can be filled from the bottom up with a for, with no recursion. And since only the last three matter, three variables are enough."},
     SLIPS(degraus_slips), degraus_explain, false},
};
