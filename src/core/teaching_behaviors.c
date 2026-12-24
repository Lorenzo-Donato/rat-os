/* Slips and texts of the missions on polymorphism, strategies and
 * comparators. */
#include <stdio.h>

#include "core/teaching_parts.h"

/* --- oficio ------------------------------------------------------------------ */

/* The colony, with what a slip takes a builder for. */
static void colony(const MissionInput *in, int (*builds)(int strength, int hours), int meal, char *out, size_t size)
{
    const int hours = (int)in->v[0];
    int yield = 0, food = 0;
    for (int k = 2; k + 1 < in->count; k += 2) {
        const int kind = (int)in->v[k], strength = (int)in->v[k + 1];
        yield += kind == 0 ? strength * hours : kind == 1 ? strength + hours : builds(strength, hours);
        food += kind == 0 ? 3 : kind == 1 ? 1 : meal;
    }
    snprintf(out, size, "Producao: %d\nComida: %d\n", yield, food);
}

static int as_miner(int strength, int hours) { return strength * hours; }
static int as_builder(int strength, int hours) { return strength * hours / 2; }
static int halved_first(int strength, int hours) { return strength / 2 * hours; }

OUTPUT(oficio_miner) { colony(in, as_miner, 3, out, size); }
OUTPUT(oficio_half) { colony(in, as_builder, 3, out, size); }
OUTPUT(oficio_order) { colony(in, halved_first, 2, out, size); }

static const Slip oficio_slips[] = {
    {oficio_miner,
     {"Que tabela está na casa 2 de oficios?",
      "Which table is in cell 2 of trades?"},
     {"O construtor trabalha e come como um minerador. Crie a tabela dele, com duas funções suas, e ponha-a na casa 2.",
      "The builder works and eats like a miner. Make its table, with two functions of its own, and put it in cell 2."}},
    {oficio_half,
     {"As duas funções do construtor são dele?",
      "Are both functions of the builder its own?"},
     {"A produção está certa, mas ele ainda come 3. A tabela tem duas casas: rende e come.",
      "The output is right, but it still eats 3. The table has two cells: yield and eat."}},
    {oficio_order,
     {"5 / 2 * 3 e 5 * 3 / 2 dão o mesmo?",
      "Are 5 / 2 * 3 and 5 * 3 / 2 the same?"},
     {"A divisão veio antes e jogou fora meia unidade. Multiplique primeiro: forca * horas / 2.",
      "The division came first and threw away half a unit. Multiply first: strength * hours / 2."}},
};

static void oficio_explain(const MissionInput *in, char *out, size_t size)
{
    int count[3] = {0};
    for (int k = 2; k + 1 < in->count; k += 2) {
        count[in->v[k]]++;
    }
    snprintf(out, size, tell_english() ? "In %d hour(s): %d miner(s), %d scout(s) and %d builder(s). The food is %d * 3 + %d + %d * 2."
                                       : "Em %d hora(s): %d minerador(es), %d batedor(es) e %d construtor(es). A comida é %d * 3 + %d + %d * 2.",
             (int)in->v[0], count[0], count[1], count[2], count[0], count[1], count[2]);
}

/* --- cerebro ----------------------------------------------------------------- */

enum { EATS_FIRST, NEVER_EATS, EATS_EARLY, NEVER_FLEES };

static void turns(const MissionInput *in, int slip, char *out, size_t size)
{
    int x = 0, energy = 5;
    out[0] = 0;
    for (int i = 1; i < in->count; i++) {
        const bool danger = in->v[i] != 0 && slip != NEVER_FLEES;
        const bool hungry = energy < (slip == EATS_EARLY ? 5 : 4) && slip != NEVER_EATS;
        const bool eats = hungry && (!danger || slip == EATS_FIRST);
        x += eats ? 0 : danger ? -2 : 1;
        energy += eats ? 3 : -1;
        tell_int(out, size, "", x);
        tell_text(out, size, " ");
    }
    tell_int(out, size, "\nEnergia: ", energy);
    tell_text(out, size, "\n");
}

OUTPUT(cerebro_eats_first) { turns(in, EATS_FIRST, out, size); }
OUTPUT(cerebro_never_eats) { turns(in, NEVER_EATS, out, size); }
OUTPUT(cerebro_eats_early) { turns(in, EATS_EARLY, out, size); }
OUTPUT(cerebro_brave) { turns(in, NEVER_FLEES, out, size); }

static const Slip cerebro_slips[] = {
    {cerebro_eats_first,
     {"Com fome e com perigo, qual vem primeiro?",
      "Hungry and in danger, which comes first?"},
     {"O rato parou para comer com um gato na porta. Pergunte pelo perigo antes da fome.",
      "The rat stopped to eat with a cat at the door. Ask about the danger before the hunger."}},
    {cerebro_never_eats,
     {"Quando a energia cai abaixo de 4, quem cuida disso?",
      "When the energy falls below 4, who takes care of it?"},
     {"O rato nunca come. Falta o segundo caso: sem perigo e com energia menor que 4, return come.",
      "The rat never eats. The second case is missing: without danger and with energy below 4, return come."}},
    {cerebro_eats_early,
     {"Com energia 4 ele já deve comer?",
      "With energy 4, should it eat already?"},
     {"Ele come cedo demais: 4 não é menor que 4. Use < 4, e não <= 4.",
      "It eats too soon: 4 is not below 4. Use < 4, not <= 4."}},
    {cerebro_brave,
     {"O argumento perigo é usado?",
      "Is the argument perigo used?"},
     {"O rato nunca foge. Quando perigo não é 0, a resposta é a função foge.",
      "The rat never flees. When perigo is not 0, the answer is the function foge."}},
};

static void cerebro_explain(const MissionInput *in, char *out, size_t size)
{
    static const char *const plans[] = {"procura", "come", "foge"};
    int energy = 5;
    snprintf(out, size, "%s", tell_english() ? "With energy 5 at first, the plans are " : "Com energia 5 no começo, os planos são ");
    for (int i = 1; i < in->count && i <= 5; i++) {
        const int plan = in->v[i] != 0 ? 2 : energy < 4;
        energy += plan == 1 ? 3 : -1;
        tell_text(out, size, i > 1 ? ", " : "");
        tell_text(out, size, plans[plan]);
    }
    tell_text(out, size, in->count > 6 ? ", ..." : ".");
}

/* --- comparador -------------------------------------------------------------- */

typedef struct {
    int id, hunger;
} Queued;

static int order_of(const Queued *a, const Queued *b, bool by_hunger)
{
    return by_hunger && a->hunger != b->hunger ? b->hunger - a->hunger : a->id - b->id;
}

/* A bubble, with so many passes, an order and what each swap takes. */
static void bubbled(const MissionInput *in, int passes, int sign, bool only_ids, char *out, size_t size)
{
    Queued q[MISSION_INPUTS];
    const int n = (int)in->v[1];
    for (int i = 0; i < n; i++) {
        q[i] = (Queued){(int)in->v[2 + 2 * i], (int)in->v[3 + 2 * i]};
    }
    for (int turn = 0; turn < passes; turn++) {
        for (int i = 0; i + 1 < n; i++) {
            if (sign * order_of(&q[i], &q[i + 1], in->v[0] != 0) > 0) {
                const Queued a = q[i], b = q[i + 1];
                q[i] = (Queued){b.id, only_ids ? a.hunger : b.hunger};
                q[i + 1] = (Queued){a.id, only_ids ? b.hunger : a.hunger};
            }
        }
    }
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        tell_int(out, size, "", q[i].id);
        tell_int(out, size, ":", q[i].hunger);
        tell_text(out, size, " ");
    }
}

OUTPUT(comparador_torn) { bubbled(in, (int)in->v[1] - 1, 1, true, out, size); }
OUTPUT(comparador_reversed) { bubbled(in, (int)in->v[1] - 1, -1, false, out, size); }
OUTPUT(comparador_one_pass) { bubbled(in, 1, 1, false, out, size); }

static const Slip comparador_slips[] = {
    {comparador_torn,
     {"O rato 7 tinha fome 1. Com que fome ele acabou?",
      "Rat 7 had hunger 1. With which hunger did it end?"},
     {"A troca levou só os 4 primeiros bytes: o id mudou de lugar e a fome ficou. Troque os bytes todos, com k < bytes.",
      "The swap took only the first 4 bytes: the id moved and the hunger stayed. Swap all the bytes, with k < bytes."}},
    {comparador_reversed,
     {"cmp(a, b) > 0 quer dizer que a vem antes ou depois?",
      "Does cmp(a, b) > 0 mean a comes before or after?"},
     {"Saiu ao contrário. cmp maior que 0 diz que a vem depois de b: é aí que os vizinhos trocam.",
      "It came out backwards. cmp above 0 says a comes after b: that is when the neighbors swap."}},
    {comparador_one_pass,
     {"Uma passada leva todos ao lugar?",
      "Does one pass bring everyone to their place?"},
     {"Uma passada só leva o último ao fim. Repita a bolha n - 1 vezes, ou até uma passada sem trocas.",
      "One pass only brings the last one to the end. Repeat the bubble n - 1 times, or until a pass with no swaps."}},
};

static void comparador_explain(const MissionInput *in, char *out, size_t size)
{
    const bool en = tell_english();
    snprintf(out, size, "%s", in->v[0] != 0 ? (en ? "By hunger, the largest first. " : "Pela fome, a maior primeiro. ") : (en ? "By id. " : "Pelo id. "));
    tell_text(out, size, en ? "Each rat is a pair id:hunger that moves whole: " : "Cada rato é um par id:fome que anda inteiro: ");
    for (int i = 0; i < in->v[1] && i < 3; i++) {
        tell_int(out, size, i > 0 ? ", " : "", (int)in->v[2 + 2 * i]);
        tell_int(out, size, ":", (int)in->v[3 + 2 * i]);
    }
    tell_text(out, size, in->v[1] > 3 ? ", ..." : ".");
}

/* --- the texts --------------------------------------------------------------- */

const Teaching behavior_teachings[BEHAVIOR_TEACHINGS] = {
    {"oficio",
     {"Polimorfismo é a mesma chamada com comportamentos diferentes. Em C, o objeto leva um ponteiro para a tabela do "
      "seu ofício, uma struct só de funções. r.oficio->rende(&r, horas) faz o que aquele rato sabe fazer.",
      "Polymorphism is the same call with different behaviors. In C, the object carries a pointer to the table of its "
      "trade, a struct made only of functions. r.trade->yield(&r, hours) does what that rat knows how to do."},
     {"O laço não tem um if sequer sobre o tipo. Ofício novo é tabela nova: nada do que já funcionava é tocado. É assim "
      "que o C++ faz funções virtuais e o Linux trata cada sistema de arquivos.",
      "The loop does not have a single if about the type. A new trade is a new table: nothing that worked is touched. "
      "This is how C++ makes virtual functions and how Linux handles each file system."},
     {"Um switch (tipo) dentro de rende e outro dentro de come. Com poucos tipos lê-se bem; com muitos, cada ofício novo "
      "mexe em todos os switch.",
      "A switch (type) inside yield and another inside eat. With few types it reads well; with many, each new trade "
      "touches every switch."},
     SLIPS(oficio_slips), oficio_explain, true},
    {"cerebro",
     {"Uma função pode devolver outra: o typedef dá um nome curto ao tipo, Plano. Quem decide e quem faz ficam "
      "separados. O rato troca de comportamento no meio do jogo só trocando o que está em r.plano.",
      "A function can return another one: the typedef gives the type a short name, Plano. Who decides and who acts stay "
      "apart. The rat changes its behavior in the middle of the game just by changing what is in r.plano."},
     {"Os if vão do mais urgente ao menos urgente, e o primeiro return decide. O laço chama r.plano(&r) sem saber qual "
      "é: um plano novo entra em escolhe, e só lá.",
      "The ifs go from the most urgent to the least, and the first return decides. The loop calls r.plano(&r) without "
      "knowing which it is: a new plan goes into escolhe, and only there."},
     {"Numa linha: return perigo ? foge : r->energia < 4 ? come : procura; O ?: também escolhe entre funções, pois são "
      "valores como outros.",
      "In one line: return perigo ? foge : r->energia < 4 ? come : procura; The ?: also chooses between functions, for "
      "they are values like any other."},
     SLIPS(cerebro_slips), cerebro_explain, false},
    {"comparador",
     {"Para ordenar basta saber responder uma pergunta: qual dos dois vem antes? cmp responde. A ordenação cuida de "
      "endereços e bytes, sem saber se são ratos ou letras. A mesma função serve para id e para fome.",
      "To sort, it is enough to answer one question: which of the two comes first? cmp answers it. The sort deals in "
      "addresses and bytes, without knowing if they are rats or letters. The same function serves for id and for hunger."},
     {"i * bytes acha qualquer elemento, seja do tamanho que for, e trocar todos os bytes leva o rato inteiro. Toda "
      "decisão sobre a ordem mora em cmp: outra ordem é outra função pequena.",
      "i * bytes finds any element, whatever its size, and swapping every byte takes the whole rat. Every decision about "
      "the order lives in cmp: another order is another small function."},
     {"Ordene um vetor de ponteiros para os ratos: cada troca move 4 bytes, por maior que seja a struct, e os ratos "
      "ficam onde estão.",
      "Sort an array of pointers to the rats: each swap moves 4 bytes, however large the struct is, and the rats stay "
      "where they are."},
     SLIPS(comparador_slips), comparador_explain, false},
};
