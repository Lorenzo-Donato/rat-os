/* Slips and texts of the missions on callbacks, tables, states and
 * events. */
#include <stdio.h>

#include "core/teaching_lists.h"
#include "core/teaching_parts.h"

/* --- cada -------------------------------------------------------------------- */

static int obey(int which, int x) { return which == 0 ? x * 2 : which == 1 ? -x : x > 9 ? 9 : x; }

/* The first ones obey, so many times each. */
static void obeyed(const MissionInput *in, int first, int times, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    for (int i = 0; i < in->v[1]; i++) {
        v[i] = in->v[2 + i];
        for (int k = 0; i < first && k < times; k++) {
            v[i] = obey((int)in->v[0], (int)v[i]);
        }
    }
    tell_spaced(v, (int)in->v[1], out, size);
}

OUTPUT(cada_dropped) { obeyed(in, 0, 0, out, size); }
OUTPUT(cada_first) { obeyed(in, 1, 1, out, size); }
OUTPUT(cada_twice) { obeyed(in, (int)in->v[1], 2, out, size); }

static const Slip cada_slips[] = {
    {cada_dropped,
     {"f(v[i]) muda v[i] ou só responde?",
      "Does f(v[i]) change v[i], or only answer?"},
     {"A resposta de f se perdeu: ela recebe uma cópia do valor e devolve outro. Grave-o de volta: v[i] = f(v[i]).",
      "The answer of f was lost: it gets a copy of the value and returns another. Write it back: v[i] = f(v[i])."}},
    {cada_first,
     {"Quantos valores passaram por f?",
      "How many values went through f?"},
     {"Só o primeiro obedeceu. O laço precisa chamar f para cada i, de 0 a n - 1.",
      "Only the first one obeyed. The loop must call f for each i, from 0 to n - 1."}},
    {cada_twice,
     {"Quantas vezes f é chamada para cada valor?",
      "How many times is f called for each value?"},
     {"Cada valor passou por f duas vezes. Chame uma vez só e guarde a resposta.",
      "Each value went through f twice. Call it once and keep the answer."}},
};

static void cada_explain(const MissionInput *in, char *out, size_t size)
{
    static const char *const names[] = {"dobra", "nega", "limita"};
    snprintf(out, size, tell_english() ? "f is %s. For the first value, f(%d) returns %d, and that is what goes in v[0]." : "f é %s. Para o primeiro valor, f(%d) devolve %d, e é isso que fica em v[0].",
             names[in->v[0]], (int)in->v[2], obey((int)in->v[0], (int)in->v[2]));
}

/* --- despacho ---------------------------------------------------------------- */

enum { NEVER_COUNTS, SLEEPS_INSTEAD, STOPS_THERE };

static void desk(const MissionInput *in, int slip, char *out, size_t size)
{
    int energy = 10, ignored = 0;
    for (int k = 1; k + 1 < in->count; k += 2) {
        const int order = (int)in->v[k], v = (int)in->v[k + 1];
        const bool unknown = order < 0 || order > 2;
        ignored += unknown && slip != NEVER_COUNTS && slip != SLEEPS_INSTEAD;
        if (unknown && slip == STOPS_THERE) {
            break;
        }
        energy += order == 0 ? v : order == 1 ? -v : order == 2 || (unknown && slip == SLEEPS_INSTEAD);
    }
    snprintf(out, size, "Energia: %d\nIgnoradas: %d\n", energy, ignored);
}

OUTPUT(despacho_uncounted) { desk(in, NEVER_COUNTS, out, size); }
OUTPUT(despacho_default) { desk(in, SLEEPS_INSTEAD, out, size); }
OUTPUT(despacho_stops) { desk(in, STOPS_THERE, out, size); }

static const Slip despacho_slips[] = {
    {despacho_uncounted,
     {"Quem conta as ordens que ninguém atende?",
      "Who counts the orders nobody answers?"},
     {"A energia está certa, mas as ordens fora da tabela não foram contadas. Some 1 a ignoradas quando pular uma.",
      "The energy is right, but the orders outside the table were not counted. Add 1 to ignored when you skip one."}},
    {despacho_default,
     {"Uma ordem desconhecida deve fazer alguma coisa?",
      "Should an unknown order do anything?"},
     {"A ordem fora da tabela virou um sono. Ela não muda a energia: só soma 1 a ignoradas.",
      "The order outside the table became a nap. It does not change the energy: it only adds 1 to ignored."}},
    {despacho_stops,
     {"Depois de uma ordem estranha, o que acontece com as outras?",
      "After a strange order, what happens to the others?"},
     {"O programa parou na primeira ordem desconhecida. Pule só aquela, com continue, e siga lendo.",
      "The program stopped at the first unknown order. Skip only that one, with continue, and go on reading."}},
};

static void despacho_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t orders[MISSION_INPUTS];
    int ignored = 0;
    const int n = (int)in->v[0];
    for (int k = 0; k < n; k++) {
        orders[k] = in->v[1 + 2 * k];
        ignored += orders[k] < 0 || orders[k] > 2;
    }
    snprintf(out, size, "%s", tell_english() ? "The orders are " : "As ordens são ");
    tell_values(out, size, orders, n);
    tell_int(out, size, tell_english() ? ". The table has cells 0 to 2, so it leaves out " : ". A tabela tem as casas de 0 a 2, então ficam de fora ", ignored);
    tell_text(out, size, ".");
}

/* --- maquina ----------------------------------------------------------------- */

enum { KEEPS_LOOKING, GIVES_UP_EASILY, NEVER_RESTS };

static void rounds(const MissionInput *in, int slip, char *out, size_t size)
{
    char state[3] = "P";
    out[0] = 0;
    for (int i = 1; i < in->count; i++) {
        const int noise = (int)in->v[i];
        if (state[0] == 'P') {
            state[0] = noise > 5 ? 'I' : 'P';
        } else if (state[0] == 'I') {
            state[0] = noise > 5 ? 'C' : slip == KEEPS_LOOKING ? 'I' : 'P';
        } else if (slip != NEVER_RESTS) {
            state[0] = noise <= (slip == GIVES_UP_EASILY ? 5 : 0) ? 'P' : 'C';
        }
        state[1] = ' ';
        tell_text(out, size, state);
    }
}

OUTPUT(maquina_looking) { rounds(in, KEEPS_LOOKING, out, size); }
OUTPUT(maquina_easy) { rounds(in, GIVES_UP_EASILY, out, size); }
OUTPUT(maquina_restless) { rounds(in, NEVER_RESTS, out, size); }

static const Slip maquina_slips[] = {
    {maquina_looking,
     {"De I, o que acontece com um ruído baixo?",
      "From I, what happens with a low noise?"},
     {"O guarda fica investigando para sempre. Com ruído de 5 ou menos, investiga deve voltar para patrulha.",
      "The guard goes on investigating forever. With a noise of 5 or less, investigate must go back to patrol."}},
    {maquina_easy,
     {"Que ruído faz a caça acabar?",
      "Which noise ends the chase?"},
     {"A caça acabou com um ruído baixo. Só o silêncio, ruído igual a 0, manda o guarda de volta à patrulha.",
      "The chase ended with a low noise. Only silence, a noise equal to 0, sends the guard back on patrol."}},
    {maquina_restless,
     {"Como se sai do estado C?",
      "How do you leave state C?"},
     {"Quem entrou na caça não saiu mais. Falta a saída de C: com ruído 0, g->age = patrulha.",
      "Whoever started the chase never left it. The way out of C is missing: with noise 0, g->act = patrol."}},
};

static void maquina_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s", tell_english() ? "The noises are " : "Os ruídos são ");
    tell_values(out, size, in->v + 1, in->count - 1);
    tell_text(out, size, tell_english() ? ". It starts in P. Only more than 5 leads to I, and from I to C; only 0 leaves C."
                                        : ". Começa em P. Só mais de 5 leva a I, e de I a C; só 0 tira de C.");
}

/* --- eventos ----------------------------------------------------------------- */

OUTPUT(eventos_first)
{
    snprintf(out, size, "Soma: %d\nMaior: 0\nDepois: 0\n", sum_of(in->v + 1, in->count - 1));
}
OUTPUT(eventos_last)
{
    snprintf(out, size, "Soma: 0\nMaior: %d\nDepois: %d\n", (int)in->v[1], in->count - 2);
}
OUTPUT(eventos_not_last)
{
    const int n = in->count - 1;
    snprintf(out, size, "Soma: %d\nMaior: %d\nDepois: 0\n", sum_of(in->v + 1, n), n > 1 ? extreme_of(in->v + 2, n - 1, 0, 1) : 0);
}

static const Slip eventos_slips[] = {
    {eventos_first,
     {"Quantos ouvintes há em c->n?",
      "How many listeners are there in c->n?"},
     {"Só o primeiro foi chamado. publica precisa de um laço de 0 a c->n - 1.",
      "Only the first one was called. publica needs a loop from 0 to c->n - 1."}},
    {eventos_last,
     {"Ao assinar, onde entra o novo ouvinte?",
      "When it signs up, where does the new listener go?"},
     {"Só o último ouviu. Ou publica chama só um, ou assina grava sempre na mesma casa: o novo entra em c->n, e c->n "
      "cresce.",
      "Only the last one heard. Either publica calls just one, or assina always writes to the same cell: the new one "
      "goes in c->n, and c->n grows."}},
    {eventos_not_last,
     {"O laço chega ao último ouvinte?",
      "Does the loop reach the last listener?"},
     {"O último da lista ficou sem saber. O laço vai enquanto i < c->n, e não i < c->n - 1.",
      "The last in the list did not get to know. The loop goes on while i < c->n, not i < c->n - 1."}},
};

static void eventos_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s", tell_english() ? "The events are " : "Os eventos são ");
    tell_values(out, size, in->v + 1, in->count - 1);
    tell_int(out, size, tell_english() ? ". Two listeners hear them all; the third signs up after the first one and hears " : ". Dois ouvintes ouvem todos; o terceiro assina depois do primeiro e ouve ", in->count - 2);
    tell_text(out, size, ".");
}

/* --- the texts --------------------------------------------------------------- */

const Teaching callback_teachings[CALLBACK_TEACHINGS] = {
    {"cada",
     {"O código de uma função também mora na memória, e o nome dela é o seu endereço. int (*f)(int) é uma variável que "
      "guarda um desses: f(3) chama a função que estiver lá. Passar f a outra função é um callback.",
      "The code of a function also lives in memory, and its name is its address. int (*f)(int) is a variable that keeps "
      "one of those: f(3) calls the function that is there. Handing f to another function is a callback."},
     {"cada cuida do percurso, f cuida da conta. Uma ordem nova não mexe no laço, e um laço novo não mexe nas ordens: as "
      "duas partes só combinam a assinatura, int (*)(int).",
      "cada takes care of the walk, f of the sum. A new order does not touch the loop, and a new loop does not touch the "
      "orders: the two only agree on the signature, int (*)(int)."},
     {"Com ponteiros: for (int *p = v; p < v + n; p++) { *p = f(*p); } Escrever (*f)(*p) também vale: é a mesma chamada, "
      "por extenso.",
      "With pointers: for (int *p = v; p < v + n; p++) { *p = f(*p); } Writing (*f)(*p) also works: it is the same call, "
      "spelled out."},
     SLIPS(cada_slips), cada_explain, true},
    {"despacho",
     {"Um vetor pode guardar funções. Numa tabela de despacho, o número da ordem é o índice, e tabela[ordem](energia, "
      "valor) escolhe e chama numa linha só, sem uma escada de else if. É assim que uma CPU atende interrupções.",
      "An array can keep functions. In a dispatch table, the number of the order is the index, and table[order](energy, "
      "value) chooses and calls in a single line, with no ladder of else if. This is how a CPU answers interrupts."},
     {"Todas as funções têm a mesma assinatura, então cabem no mesmo vetor. O índice vem de fora, e por isso é conferido "
      "antes: chamar o que está fora da tabela é pular para um endereço qualquer.",
      "All the functions have the same signature, so they fit in the same array. The index comes from outside, and so it "
      "is checked first: calling what is outside the table is jumping to any address."},
     {"Ordens com buracos, como 0, 7 e 40: preencha a tabela com [7] = dorme, deixe o resto em NULL e teste "
      "tabela[ordem] != NULL antes de chamar.",
      "Orders with gaps, like 0, 7 and 40: fill the table with [7] = sleep, leave the rest as NULL and test table[order] "
      "!= NULL before calling."},
     SLIPS(despacho_slips), despacho_explain, true},
    {"maquina",
     {"Numa máquina de estados com ponteiros, cada estado é uma função, e o objeto guarda qual delas é a de agora. Cada "
      "função só conhece as suas próprias saídas. O laço não pergunta nada: chama g.age e pronto.",
      "In a state machine with pointers, each state is a function, and the object keeps which of them is the current "
      "one. Each function knows only its own ways out. The loop asks nothing: it calls g.act and that is all."},
     {"g.age aponta sempre para o estado de agora, e só a própria função do estado o troca. Um quarto estado seria uma "
      "função a mais, sem mexer nas outras nem na main.",
      "g.act always points to the current state, and only the state's own function changes it. A fourth state would be "
      "one more function, without touching the others or main."},
     {"Um enum e um switch, como em \"O humor do rato\": tudo fica num lugar só, bom para três estados. Com ponteiros "
      "cada estado mora na sua função, bom para trinta.",
      "An enum and a switch, as in \"The rat's mood\": it all stays in one place, good for three states. With pointers "
      "each state lives in its own function, good for thirty."},
     SLIPS(maquina_slips), maquina_explain, false},
    {"eventos",
     {"Quem publica não conhece quem ouve: só guarda uma lista de funções e chama cada uma. O void *quem viaja junto e "
      "volta intacto. Com ele, a mesma função soma num lugar para um ouvinte e em outro para o segundo.",
      "Whoever publishes does not know who listens: it only keeps a list of functions and calls each one. The void *quem "
      "travels along and comes back intact. With it, the same function adds in one place for one listener and in another "
      "for the next."},
     {"As duas listas andam juntas: chama[i] e quem[i] são do mesmo ouvinte. Um ouvinte novo é uma linha de assina, e "
      "publica nunca muda. Botões, rede e jogos funcionam assim por dentro.",
      "The two lists go together: chama[i] and quem[i] belong to the same listener. A new listener is one line of "
      "assina, and publica never changes. Buttons, networks and games work like this inside."},
     {"Um vetor só, de struct { Ouvinte chama; void *quem; }: função e contexto ficam lado a lado, e não há como "
      "desencontrar os índices.",
      "A single array, of struct { Ouvinte chama; void *quem; }: function and context sit side by side, and the indexes "
      "cannot fall out of step."},
     SLIPS(eventos_slips), eventos_explain, true},
};
