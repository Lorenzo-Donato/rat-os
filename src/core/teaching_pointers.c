/* Slips and texts of acts 5 and 6: pointers and the heap. */
#include <stdio.h>

#include "core/teaching_lists.h"
#include "core/teaching_parts.h"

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

OUTPUT(extremos_no_max) { extremos_print(extreme_of(LIST(in), in->v[1], -1), in->v[1], out, size); }
OUTPUT(extremos_zero) { extremos_print(extreme_of(LIST(in), 0, -1), extreme_of(LIST(in), 0, 1), out, size); }
OUTPUT(extremos_swapped) { extremos_print(extreme_of(LIST(in), in->v[1], 1), extreme_of(LIST(in), in->v[1], -1), out, size); }
OUTPUT(extremos_starter) /* reads v[n], a zero in the test's array */
{
    extremos_print(extreme_of(LIST(in), in->v[1] < 0 ? in->v[1] : 0, -1), in->v[1], out, size);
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
    tell_int(out, size, tell_english() ? " The smallest is " : " A menor é ", extreme_of(LIST(in), in->v[1], -1));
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

const Teaching pointer_teachings[POINTER_TEACHINGS] = {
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
