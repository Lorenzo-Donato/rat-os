/* Slips and texts of the missions on Data-Oriented Design. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/teaching_parts.h"

/* --- colunas ----------------------------------------------------------------- */

enum { NO_ENERGY, EITHER_ONE, LAST_LEFT_OUT };

static void census(const MissionInput *in, int slip, char *out, size_t size)
{
    int seed = (int)in->v[0], hungry = 0, sum = 0;
    const int n = (int)in->v[1];
    for (int i = 0; i < n; i++) {
        const bool hunger = case_drawn(&seed, 10) > 5;
        const bool tired = case_drawn(&seed, 10) < 4;
        sum += case_drawn(&seed, 100);
        if (i == n - 1 && slip == LAST_LEFT_OUT) {
            break;
        }
        hungry += slip == NO_ENERGY ? hunger : slip == EITHER_ONE ? hunger || tired : hunger && tired;
    }
    snprintf(out, size, "Famintos: %d\nSoma de x: %d\nUltimo: %d\n", hungry, sum, 99 + n);
}

OUTPUT(colunas_no_energy) { census(in, NO_ENERGY, out, size); }
OUTPUT(colunas_either) { census(in, EITHER_ONE, out, size); }
OUTPUT(colunas_last) { census(in, LAST_LEFT_OUT, out, size); }

static const Slip colunas_slips[] = {
    {colunas_no_energy,
     {"Que valor há em r->energia[i] depois de separa?",
      "Which value is in r->energia[i] after separa?"},
     {"A coluna energia ficou toda em 0, e todo faminto pareceu cansado. Falta r->energia[i] = t[i].energia.",
      "The column energia was left all 0, and every hungry rat looked tired. r->energia[i] = t[i].energia is missing."}},
    {colunas_either,
     {"Basta ter fome ou é preciso também estar sem energia?",
      "Is hunger enough, or must it also be out of energy?"},
     {"O programa conta quem tem uma das duas coisas. Junte-as com &&: fome > 5 e energia < 4.",
      "The program counts whoever has one of the two. Join them with &&: fome > 5 and energia < 4."}},
    {colunas_last,
     {"O laço de famintos vai até onde?",
      "How far does the loop of famintos go?"},
     {"O último rato ficou de fora. Percorra i de 0 a r->n - 1.",
      "The last rat was left out. Walk i from 0 to r->n - 1."}},
};

static void colunas_explain(const MissionInput *in, char *out, size_t size)
{
    int seed = (int)in->v[0], hungry = 0, both = 0;
    for (int i = 0; i < in->v[1]; i++) {
        const bool hunger = case_drawn(&seed, 10) > 5;
        both += case_drawn(&seed, 10) < 4 && hunger;
        hungry += hunger;
        (void)case_drawn(&seed, 100);
    }
    snprintf(out, size, tell_english() ? "Of %d rats, %d have hunger above 5, and %d of these have energy below 4." : "De %d ratos, %d têm fome acima de 5, e destes %d têm energia abaixo de 4.",
             (int)in->v[1], hungry, both);
}

/* --- sistemas ---------------------------------------------------------------- */

enum { NOBODY_TIRES, EVERYBODY_TIRES, BOUNCES_FIRST, NEVER_BOUNCES };

static void world(const MissionInput *in, int slip, char *out, size_t size)
{
    int seed = (int)in->v[0], sum = 0, energy = 0, off = 0;
    for (int i = 0; i < in->v[1]; i++) {
        int x = case_drawn(&seed, 100);
        int v = case_drawn(&seed, 41) / 4 * 4 - 20;
        for (int t = 0; t < in->v[2]; t++) {
            x += slip == BOUNCES_FIRST ? 0 : v;
            if ((x < 0 || x > 99) && slip != NEVER_BOUNCES) {
                x = x < 0 ? 0 : 99;
                v = -v;
            }
            x += slip == BOUNCES_FIRST ? v : 0;
        }
        sum += x;
        off += x < 0 || x > 99;
        energy += 50 - (slip == NOBODY_TIRES || (v == 0 && slip != EVERYBODY_TIRES) ? 0 : (int)in->v[2]);
    }
    snprintf(out, size, "Fora: %d\nSoma de x: %d\nEnergia: %d\n", off, sum, energy);
}

OUTPUT(sistemas_tireless) { world(in, NOBODY_TIRES, out, size); }
OUTPUT(sistemas_all_tire) { world(in, EVERYBODY_TIRES, out, size); }
OUTPUT(sistemas_order) { world(in, BOUNCES_FIRST, out, size); }
OUTPUT(sistemas_no_walls) { world(in, NEVER_BOUNCES, out, size); }

static const Slip sistemas_slips[] = {
    {sistemas_tireless,
     {"Quem mexe na coluna energia?",
      "Who touches the column energia?"},
     {"As posições estão certas, mas a energia de ninguém mudou. Escreva cansa e chame-a no fim de passo.",
      "The positions are right, but nobody's energy changed. Write cansa and call it at the end of passo."}},
    {sistemas_all_tire,
     {"Quem está parado também se cansa?",
      "Does whoever stands still get tired too?"},
     {"Todos perderam energia. Só quem tem vx[i] diferente de 0 andou.",
      "They all lost energy. Only those with vx[i] other than 0 walked."}},
    {sistemas_order,
     {"Se bate vem antes de move, onde acaba quem saiu do mapa?",
      "If bate comes before move, where does whoever left the map end up?"},
     {"Alguns ratos acabaram fora do mapa: a parede foi conferida antes do passo. A ordem é move, bate, cansa.",
      "Some rats ended off the map: the wall was checked before the step. The order is move, bate, cansa."}},
    {sistemas_no_walls,
     {"Quem segura os ratos entre 0 e 99?",
      "Who keeps the rats between 0 and 99?"},
     {"Ninguém bateu na parede. passo precisa chamar bate depois de move.",
      "Nobody hit the wall. passo must call bate after move."}},
};

static void sistemas_explain(const MissionInput *in, char *out, size_t size)
{
    int seed = (int)in->v[0], moving = 0;
    for (int i = 0; i < in->v[1]; i++) {
        (void)case_drawn(&seed, 100);
        moving += case_drawn(&seed, 41) / 4 * 4 != 20;
    }
    snprintf(out, size, tell_english() ? "Of %d rats, %d move. In %d turn(s) the colony spends %d * %d = %d of energy." : "De %d ratos, %d andam. Em %d turno(s) a colônia gasta %d * %d = %d de energia.",
             (int)in->v[1], moving, (int)in->v[2], moving, (int)in->v[2], moving * (int)in->v[2]);
}

/* --- lotes ------------------------------------------------------------------- */

/* The sum when only the first `served` rats got hungrier. */
static void batches(const MissionInput *in, int calls, int served, char *out, size_t size)
{
    int seed = (int)in->v[0], sum = 0;
    for (int i = 0; i < in->v[1]; i++) {
        sum += case_drawn(&seed, 10) + (i < served);
    }
    snprintf(out, size, "Chamadas: %d\nSoma: %d\n", calls, sum);
}

OUTPUT(lotes_leftover)
{
    const int full = (int)(in->v[1] / in->v[2]);
    batches(in, full, full * (int)in->v[2], out, size);
}
OUTPUT(lotes_one_each) { batches(in, (int)in->v[1], (int)in->v[1], out, size); }
OUTPUT(lotes_one_more) { batches(in, (int)(in->v[1] / in->v[2]) + 1, (int)in->v[1], out, size); }

static const Slip lotes_slips[] = {
    {lotes_leftover,
     {"Com 10 ratos em lotes de 4, quantos sobram?",
      "With 10 rats in batches of 4, how many are left?"},
     {"Só os lotes cheios foram atendidos. O último trecho tem n - i valores, e também precisa de uma chamada.",
      "Only the full batches were served. The last stretch has n - i values, and needs a call too."}},
    {lotes_one_each,
     {"Quantas chamadas foram feitas para n valores?",
      "How many calls were made for n values?"},
     {"A soma está certa, mas houve uma chamada por rato. Passe lote valores de cada vez.",
      "The sum is right, but there was one call per rat. Hand over lote values at a time."}},
    {lotes_one_more,
     {"Quando a divisão é exata, sobra alguém?",
      "When the division is exact, is anyone left?"},
     {"Com 12 ratos em lotes de 4, houve uma chamada com 0 valores. Só chame f se ainda restar alguém.",
      "With 12 rats in batches of 4, there was a call with 0 values. Only call f if someone is still left."}},
};

static void lotes_explain(const MissionInput *in, char *out, size_t size)
{
    const int n = (int)in->v[1], batch = (int)in->v[2];
    snprintf(out, size, tell_english() ? "%d rats in batches of %d: %d full batch(es), and %d left over." : "%d ratos em lotes de %d: %d lote(s) cheio(s), e sobram %d.", n, batch, n / batch, n % batch);
}

/* --- the texts --------------------------------------------------------------- */

const Teaching data_teachings[DATA_TEACHINGS] = {
    {"colunas",
     {"Dá para guardar a colônia por rato (AoS, vetor de structs) ou por campo (SoA, struct de vetores). Quem percorre "
      "240 ratos olhando só a fome não precisa carregar id e x junto: em colunas, vem um atrás do outro só o que se usa.",
      "You can keep the colony by rat (AoS, array of structs) or by field (SoA, struct of arrays). Whoever walks 240 "
      "rats looking only at hunger need not carry id and x along: in columns, only what is used comes, one after the "
      "other."},
     {"O índice virou a identidade do rato: i é o mesmo em todas as colunas. famintos lê 2 dos 4 campos. A RatVM não "
      "mede cache, então os passos quase não mudam; o porquê está no capítulo 15 do Rat Memories (digite memorias).",
      "The index became the identity of the rat: i is the same in every column. famintos reads 2 of the 4 fields. The "
      "RatVM does not measure cache, so the steps barely change; the reason is in chapter 15 of Rat Memories (type "
      "memorias)."},
     {"Se quase todo laço usa todos os campos do mesmo rato, a ficha inteira ganha. Entre as duas há o meio: uma struct "
      "com os campos quentes e outra com os frios.",
      "If almost every loop uses all the fields of the same rat, the whole record wins. In between there is the middle "
      "way: a struct with the hot fields and another with the cold ones."},
     SLIPS(colunas_slips), colunas_explain, true},
    {"sistemas",
     {"Em Data-Oriented Design pensa-se primeiro no que muda e em quantos: um sistema é um laço que faz uma coisa só, "
      "para todos, lendo só as colunas de que precisa. Em vez de cada rato fazer tudo, tudo passa por cada sistema.",
      "Data-Oriented Design thinks first of what changes and for how many: a system is a loop that does one thing only, "
      "for all of them, reading only the columns it needs. Instead of each rat doing everything, everyone goes through "
      "each system."},
     {"Cada sistema recebe só os vetores que usa, então vê-se na assinatura o que ele pode mudar. cansa entrou sem tocar "
      "em move nem em bate. A ordem é parte da regra: bate depois de move, para ninguém ficar fora do mapa.",
      "Each system gets only the arrays it uses, so the signature shows what it can change. cansa came in without "
      "touching move or bate. The order is part of the rule: bate after move, so nobody is left off the map."},
     {"Um laço só, com as três contas por rato: menos voltas, e cada sistema deixa de poder ser testado ou dividido "
      "entre threads sozinho. Meça antes de juntar.",
      "A single loop, with the three sums for each rat: fewer turns, but no system can be tested or split between "
      "threads on its own any more. Measure before joining."},
     SLIPS(sistemas_slips), sistemas_explain, true},
    {"lotes",
     {"Um callback por entidade é flexível e caro: cada chamada tem o seu preço, e o compilador não vê o laço. Passe o "
      "trecho inteiro: a função recebe um endereço e uma quantidade, e o laço quente mora dentro dela.",
      "A callback per entity is flexible and dear: each call has its price, and the compiler cannot see the loop. Hand "
      "over the whole stretch: the function gets an address and an amount, and the hot loop lives inside it."},
     {"Com 300 ratos e lotes de 64 são 5 chamadas, e não 300. Compare os passos no F7. Um lote do tamanho certo ainda "
      "cabe no cache e pode ir para outra thread; veja o capítulo 15 do Rat Memories (digite memorias).",
      "With 300 rats and batches of 64 it takes 5 calls, not 300. Compare the steps with F7. A batch of the right size "
      "also fits in the cache and can go to another thread; see chapter 15 of Rat Memories (type memorias)."},
     {"Desconte em vez de avançar: while (n > 0) { int k = n < lote ? n : lote; f(v, k); v += k; n -= k; } Serve quando "
      "o que falta importa mais que o índice.",
      "Count down instead of moving on: while (n > 0) { int k = n < lote ? n : lote; f(v, k); v += k; n -= k; } It fits "
      "when what is left matters more than the index."},
     SLIPS(lotes_slips), lotes_explain, true},
};
