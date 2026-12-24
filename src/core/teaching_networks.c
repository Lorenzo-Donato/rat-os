#include <stdio.h>

#include "core/teaching_parts.h"

/* What R-07 knows about the pieces, the orders and the cables of a network. */

/* --- ilhas -------------------------------------------------------------------- */

/* The rooms reached from room 0, as a set of bits. */
static unsigned from_zero(const MissionInput *in)
{
    unsigned seen = 1u;
    for (int turn = 0; turn < in->v[0]; turn++) {
        for (int k = 0; k < in->v[1]; k++) {
            const unsigned a = 1u << in->v[2 + 2 * k];
            const unsigned b = 1u << in->v[3 + 2 * k];
            if ((seen & (a | b)) != 0) {
                seen |= a | b;
            }
        }
    }
    return seen;
}

/* What the starter does: only the island of room 0. */
OUTPUT(ilhas_one)
{
    (void)in;
    snprintf(out, size, "Ilhas: 1\n");
}

/* Counts every room, or all but one for each corridor. */
OUTPUT(ilhas_rooms)
{
    snprintf(out, size, "Ilhas: %d\n", (int)in->v[0]);
}

OUTPUT(ilhas_minus_corridors)
{
    snprintf(out, size, "Ilhas: %d\n", (int)(in->v[0] - in->v[1]));
}

static const Slip ilhas_slips[] = {
    {ilhas_one,
     {"Quem visita as salas que a 0 não alcança?", "Who visits the rooms that 0 does not reach?"},
     {"A visita parte só da sala 0. Repita a partir de cada sala que ainda não foi vista: cada nova partida é uma ilha.",
      "The visit starts only from room 0. Repeat from each room not yet seen: each new start is an island."}},
    {ilhas_rooms,
     {"A visita marca as vizinhas antes da próxima sala?", "Does the visit mark the neighbours before the next room?"},
     {"Cada sala contou como uma ilha. Conte só se !visto[s], e chame visita(s) logo depois.",
      "Each room counted as an island. Count only if !seen[r], and call visit(r) right after."}},
    {ilhas_minus_corridors,
     {"Todo corredor junta duas ilhas?", "Does every corridor join two islands?"},
     {"Um corredor entre salas já ligadas fecha uma volta e não junta nada. Por isso salas menos corredores falha.",
      "A corridor between rooms already joined closes a ring and joins nothing. So rooms minus corridors fails."}},
};

static void ilhas_explain(const MissionInput *in, char *out, size_t size)
{
    const unsigned seen = from_zero(in);
    int32_t left[8];
    int n = 0;
    for (int r = 0; r < in->v[0]; r++) {
        if ((seen >> r & 1u) == 0) {
            left[n++] = r;
        }
    }
    if (n == 0) {
        snprintf(out, size, tell_english() ? "From room 0 you reach them all: a single island." : "Da sala 0 se chega a todas: uma ilha só.");
        return;
    }
    snprintf(out, size, tell_english() ? "From room 0 you do not reach: " : "Da sala 0 não se chega a: ");
    tell_values(out, size, left, n);
    tell_text(out, size, tell_english() ? ". There is another island there." : ". Ali há outra ilha.");
}

/* --- boot --------------------------------------------------------------------- */

static int waits_for(const MissionInput *in, int service)
{
    int n = 0;
    for (int k = 0; k < in->v[1]; k++) {
        n += in->v[3 + 2 * k] == service;
    }
    return n;
}

/* What the starter does: nobody ever stops waiting. */
static void boot_by_number(const MissionInput *in, char *out, size_t size);

OUTPUT(boot_still_waiting)
{
    if (in->v[1] > 0) {
        snprintf(out, size, "Ciclo\n");
    } else {
        boot_by_number(in, out, size);
    }
}

OUTPUT(boot_by_number)
{
    int32_t order[8];
    for (int i = 0; i < in->v[0]; i++) {
        order[i] = i + 1;
    }
    tell_spaced(order, in->v[0], out, size);
    tell_text(out, size, "\n");
}

/* Sorts by how many each waits for, without letting go of any. */
OUTPUT(boot_by_count)
{
    int32_t order[8];
    int n = 0;
    for (int count = 0; count <= in->v[1]; count++) {
        for (int s = 1; s <= in->v[0]; s++) {
            if (waits_for(in, s) == count) {
                order[n++] = s;
            }
        }
    }
    tell_spaced(order, n, out, size);
    tell_text(out, size, "\n");
}

static const Slip boot_slips[] = {
    {boot_still_waiting,
     {"Depois que s liga, quem esperava por ele ainda espera?", "After s starts, is whoever waited for it still waiting?"},
     {"Nenhuma espera diminui, então só entram na fila os que já estavam livres, e parece haver um ciclo.",
      "No wait ever goes down, so only those already free join the queue, and there seems to be a cycle."}},
    {boot_by_number,
     {"O número do serviço diz quando ele liga?", "Does a service's number tell when it starts?"},
     {"A saída é 1, 2, 3... Os pares mandam na ordem, e o número é só um nome.",
      "The output is 1, 2, 3... The pairs rule the order, and the number is only a name."}},
    {boot_by_count,
     {"Esperar por um só é sempre melhor que por dois?", "Is waiting for one always better than for two?"},
     {"Quem espera por um só ainda pode depender do último. Diminua a espera a cada serviço que liga.",
      "Whoever waits for one may still depend on the last. Lower the wait at each service that starts."}},
};

static void boot_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t open[8];
    int n = 0;
    for (int s = 1; s <= in->v[0]; s++) {
        if (waits_for(in, s) == 0) {
            open[n++] = s;
        }
    }
    if (n == 0) {
        snprintf(out, size, tell_english() ? "Every service waits for another: nobody can be the first."
                                           : "Todo serviço espera outro: ninguém pode ser o primeiro.");
        return;
    }
    snprintf(out, size, tell_english() ? "These wait for nobody and can start: " : "Não esperam ninguém e já podem ligar: ");
    tell_values(out, size, open, n);
    tell_text(out, size, ". ");
    if (in->v[1] > 0) {
        char rule[96];
        snprintf(rule, sizeof rule, tell_english() ? "The first rule: %d before %d." : "A primeira regra: %d antes de %d.",
                 (int)in->v[2], (int)in->v[3]);
        tell_text(out, size, rule);
    }
}

/* --- cabos -------------------------------------------------------------------- */

/* The work of teste.c, with a root that climbs at most `steps`. */
static int cable_total(const MissionInput *in, int steps)
{
    int parent[8];
    int total = 0;
    for (int s = 0; s < 8; s++) {
        parent[s] = s;
    }
    for (int k = 0; k < in->v[1]; k++) {
        int a = in->v[2 + 3 * k];
        int b = in->v[3 + 3 * k];
        for (int i = 0; i < steps; i++) {
            a = parent[a];
            b = parent[b];
        }
        if (a != b) {
            parent[a] = b;
            total += in->v[4 + 3 * k];
        }
    }
    return total;
}

OUTPUT(cabos_one_step)
{
    snprintf(out, size, "Cabos: %d\n", cable_total(in, 1));
}

/* The root of s is s: every cable seems to join two groups. */
OUTPUT(cabos_all)
{
    snprintf(out, size, "Cabos: %d\n", cable_total(in, 0));
}

static const Slip cabos_slips[] = {
    {cabos_one_step,
     {"O pai de s é sempre o fim da subida?", "Is the parent of s always the end of the climb?"},
     {"A função sobe um degrau. Duas salas do mesmo grupo param em lugares diferentes, e um cabo inútil é pago.",
      "The function climbs one step. Two rooms of one group stop at different places, and a useless cable is paid for."}},
    {cabos_all,
     {"Algum cabo ficou de fora?", "Was any cable left out?"},
     {"Todos foram pagos: a função devolve a própria sala. Suba por pai[s] enquanto ele for diferente de s.",
      "All were paid for: the function returns the room itself. Climb by pai[s] while it differs from s."}},
};

static void cabos_explain(const MissionInput *in, char *out, size_t size)
{
    int group[8];
    for (int s = 0; s < 8; s++) {
        group[s] = s;
    }
    for (int k = 0; k < in->v[1]; k++) {
        const int a = in->v[2 + 3 * k];
        const int b = in->v[3 + 3 * k];
        const int from = group[a];
        const int to = group[b];
        if (from == to) {
            snprintf(out, size, tell_english() ? "Cable %d joins %d and %d, already in one group: raiz must give the same room for both."
                                               : "O cabo %d liga %d e %d, já do mesmo grupo: raiz deve dar a mesma sala para as duas.",
                     k + 1, a, b);
            return;
        }
        for (int s = 0; s < 8; s++) {
            group[s] = group[s] == from ? to : group[s];
        }
    }
    snprintf(out, size, tell_english() ? "Here no cable closes a ring: all %d are paid for." : "Aqui nenhum cabo fecha volta: todos os %d são pagos.",
             (int)in->v[1]);
}

/* --- the texts ---------------------------------------------------------------- */

const Teaching network_teachings[NETWORK_TEACHINGS] = {
    {"ilhas",
     {"Uma visita marca tudo o que se alcança de uma sala: é uma ilha inteira. Uma rede pode ter várias, então o laço de fora procura outra sala sem marca e começa de novo dali.",
      "A visit marks all that can be reached from a room: a whole island. A network may have several, so the outer loop looks for another room with no mark and starts again there."},
     {"Invariante: quando o laço chega a s, toda sala antes de s já está marcada, e ilhas conta as visitas feitas. Uma sala marcada não abre outra ilha.",
      "Invariant: when the loop gets to r, every room before r is marked, and islands counts the visits made. A marked room does not open another island."},
     {"Sem visita: comece com n ilhas e, a cada corredor que junta dois grupos diferentes, tire uma.",
      "With no visit: start with n islands and, for each corridor that joins two different groups, take one away."},
     SLIPS(ilhas_slips), ilhas_explain, true},
    {"boot",
     {"Guarde quantos cada serviço ainda espera. Quem espera 0 entra na fila. Ao sair da fila, ele liga, e os que dependiam dele esperam um a menos: quem chegar a 0 entra também.",
      "Keep how many each service still waits for. Whoever waits for 0 joins the queue. On leaving it, it starts, and those that depended on it wait for one less: whoever gets to 0 joins too."},
     {"Quem está na fila não espera ninguém que esteja fora dela. Num ciclo, cada um espera outro, nenhum chega a 0 e a fila acaba cedo: fim < n.",
      "Whoever is in the queue waits for nobody outside it. In a cycle each waits for another, none gets to 0 and the queue ends early: tail < n."},
     {"Sem fila: repita n vezes, procurando em 1..n um serviço que não ligou e espera 0. São mais voltas.",
      "With no queue: repeat n times, looking in 1..n for a service not started that waits for 0. It takes more turns."},
     SLIPS(boot_slips), boot_explain, true},
    {"cabos",
     {"Cada grupo de salas é uma árvore contada ao contrário: pai[s] sobe um degrau, e a raiz é pai de si mesma. Duas salas estão no mesmo grupo quando têm a mesma raiz.",
      "Each group of rooms is a tree told backwards: pai[s] climbs one step, and the root is its own parent. Two rooms are in the same group when they have the same root."},
     {"Os cabos vêm em ordem de preço. O primeiro que junta dois grupos é o mais barato que faz isso; se as raízes são iguais, ele não acrescenta nada.",
      "The cables come in order of price. The first to join two groups is the cheapest that does; if the roots are the same, it adds nothing."},
     {"Recursão: if (pai[s] == s) { return s; } return raiz(pai, pai[s]);",
      "Recursion: if (pai[s] == s) { return s; } return raiz(pai, pai[s]);"},
     SLIPS(cabos_slips), cabos_explain, true},
};
