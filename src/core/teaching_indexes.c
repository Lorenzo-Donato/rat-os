/* Slips and texts of act 7: a hash table, a list, a tree, a heap and searches. */
#include <stdio.h>
#include <string.h>

#include "core/teaching_parts.h"

/* --- tabela ------------------------------------------------------------------- */

/* The place of the first label seen before, or 0. by: labels are told
 * apart only by the remainder of this. */
static int again_at(const MissionInput *in, int by)
{
    for (int i = 2; i < in->count; i++) {
        for (int k = 1; k < i; k++) {
            if (in->v[k] % by == in->v[i] % by) {
                return i;
            }
        }
    }
    return 0;
}

static void say_again(int label, char *out, size_t size) { snprintf(out, size, "Repetida: %d\n", label); }
OUTPUT(tabela_drawer) { int i = again_at(in, 64); say_again(i > 0 ? (int)in->v[i] : -1, out, size); }
OUTPUT(tabela_never) { (void)in; say_again(-1, out, size); }
OUTPUT(tabela_place) { int i = again_at(in, 100000); say_again(i > 0 ? i - 1 : -1, out, size); }

static const Slip tabela_slips[] = {
    {tabela_drawer,
     {"65 % 64 e 1 % 64 dão o mesmo. São a mesma etiqueta?", "65 % 64 and 1 % 64 are the same. Are they the same label?"},
     {"Gaveta ocupada não quer dizer repetida: compare a etiqueta guardada. Se for outra, olhe a gaveta seguinte.",
      "A taken drawer does not mean repeated: compare the label kept there. If it is another, look in the next drawer."}},
    {tabela_never,
     {"Quando a função devolve alguma coisa além de -1?", "When does the function return anything but -1?"},
     {"A resposta é sempre -1. Confira se cada etiqueta é guardada, e se a comparação é feita antes de guardar.",
      "The answer is always -1. Check that each label is kept, and that it is compared before being kept."}},
    {tabela_place,
     {"O pedido é a etiqueta ou o lugar dela?", "Is the request the label or its place?"},
     {"Você devolveu o índice. Devolva a etiqueta: v[i].", "You returned the index. Return the label: v[i]."}},
};

static void tabela_explain(const MissionInput *in, char *out, size_t size)
{
    int i = again_at(in, 100000);
    if (i == 0) {
        snprintf(out, size, "%s", tell_english() ? "All the labels are different: -1." : "Todas as etiquetas são diferentes: -1.");
        return;
    }
    snprintf(out, size, tell_english() ? "The label at index %d, %d, had shown up before." : "A etiqueta do índice %d, %d, já tinha aparecido.", i - 1, (int)in->v[i]);
}

/* --- lista -------------------------------------------------------------------- */

static int in_order(const MissionInput *in, int sign, bool once, int32_t *v)
{
    int n = 0;
    for (int i = 1; i < in->count; i++) {
        int k = 0;
        while (k < n && v[k] * sign < in->v[i] * sign) {
            k++;
        }
        if (once && k < n && v[k] == in->v[i]) {
            continue;
        }
        memmove(v + k + 1, v + k, sizeof v[0] * (size_t)(n - k));
        v[k] = in->v[i];
        n++;
    }
    return n;
}

OUTPUT(lista_front)
{
    int32_t v[MISSION_INPUTS];
    int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        v[i] = in->v[n - i];
    }
    tell_spaced(v, n, out, size);
}

OUTPUT(lista_back) { tell_spaced(LIST(in), out, size); }

OUTPUT(lista_once)
{
    int32_t v[MISSION_INPUTS + 1];
    tell_spaced(v, in_order(in, 1, true, v), out, size);
}

static const Slip lista_slips[] = {
    {lista_front,
     {"Onde cada cano novo entra na lista?", "Where does each new pipe enter the list?"},
     {"Todos entram na frente, então a lista sai ao contrário da chegada. Ande até o primeiro que não é menor, e ligue antes dele.",
      "All enter at the front, so the list comes out in reverse. Walk to the first that is not smaller, and link before it."}},
    {lista_back,
     {"A lista está em ordem de metros ou de chegada?", "Is the list in order of metres or of arrival?"},
     {"Cada cano foi para o fim. Pare antes: no primeiro cano que não é menor que o novo.",
      "Each pipe went to the end. Stop earlier: at the first pipe that is not smaller than the new one."}},
    {lista_once,
     {"Dois canos podem ter os mesmos metros?", "Can two pipes have the same metres?"},
     {"Os repetidos sumiram. Dois canos iguais são dois canos: os dois ficam na lista.", "The repeated ones vanished. Two equal pipes are two pipes: both stay in the list."}},
};

static void lista_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS + 1];
    int n = in_order(in, 1, false, v);
    snprintf(out, size, "%s", tell_english() ? "Arriving as " : "Chegam ");
    tell_values(out, size, LIST(in));
    tell_text(out, size, tell_english() ? ", the list ends as " : ", e a lista fica ");
    tell_values(out, size, v, n);
    tell_text(out, size, ".");
}

/* --- arvore ------------------------------------------------------------------- */

typedef struct {
    int left[MISSION_INPUTS];
    int right[MISSION_INPUTS];   /* 0: none. 1 is the root */
} Shape;

static void plant(const MissionInput *in, Shape *t)
{
    memset(t, 0, sizeof *t);
    for (int i = 2; i < in->count; i++) {
        int at = 1;
        for (;;) {
            int *side = in->v[i] < in->v[at] ? &t->left[at] : &t->right[at];
            if (*side == 0) {
                *side = i;
                break;
            }
            at = *side;
        }
    }
}

static int height(const MissionInput *in, const Shape *t, int at)
{
    if (at == 0 || at >= in->count) {
        return 0;
    }
    int l = height(in, t, t->left[at]);
    int r = height(in, t, t->right[at]);
    return 1 + (l > r ? l : r);
}

static void say_height(int h, char *out, size_t size) { snprintf(out, size, "Altura: %d\n", h); }

OUTPUT(arvore_left)
{
    Shape t;
    plant(in, &t);
    int h = 0;
    for (int at = in->count > 1 ? 1 : 0; at != 0; at = t.left[at]) {
        h++;
    }
    say_height(h, out, size);
}

OUTPUT(arvore_nodes) { say_height(in->count - 1, out, size); }

OUTPUT(arvore_edges)
{
    Shape t;
    plant(in, &t);
    say_height(height(in, &t, 1) - 1, out, size);
}

static const Slip arvore_slips[] = {
    {arvore_left,
     {"Todo túnel fundo fica do lado esquerdo?", "Is every deep tunnel on the left side?"},
     {"Só o lado esquerdo foi visitado. Peça a altura dos dois lados, e fique com a maior.",
      "Only the left side was visited. Ask for the height of both sides, and keep the larger."}},
    {arvore_nodes,
     {"Você está contando níveis ou túneis?", "Are you counting levels or tunnels?"},
     {"Somar os dois lados conta todos os túneis. A altura usa só o lado mais fundo: a maior, não a soma.",
      "Adding both sides counts every tunnel. The height uses only the deeper side: the larger, not the sum."}},
    {arvore_edges,
     {"Quantos níveis tem uma árvore com um túnel só?", "How many levels has a tree with a single tunnel?"},
     {"Falta um nível. Sem túnel a altura é 0, e um túnel sozinho tem altura 1.", "One level is missing. With no tunnel the height is 0, and a tunnel alone has height 1."}},
};

static void arvore_explain(const MissionInput *in, char *out, size_t size)
{
    Shape t;
    if (in->count < 2) {
        snprintf(out, size, "%s", tell_english() ? "There is no tunnel: 0 levels." : "Não há túnel nenhum: 0 níveis.");
        return;
    }
    plant(in, &t);
    snprintf(out, size, tell_english() ? "From tunnel %d, the left has %d level(s) and the right, %d. Plus the entrance's."
                                       : "Do túnel %d, a esquerda tem %d nível(is), e a direita, %d. Mais o da entrada.",
             (int)in->v[1], height(in, &t, t.left[1]), height(in, &t, t.right[1]));
}

/* --- triagem ------------------------------------------------------------------ */

static int32_t take(int32_t *h, int *n)
{
    int32_t top = h[0];
    int32_t x = h[--*n];
    int i = 0;
    while (2 * i + 1 < *n) {
        int f = 2 * i + 1;
        f += f + 1 < *n && h[f + 1] > h[f];
        if (h[f] <= x) {
            break;
        }
        h[i] = h[f];
        i = f;
    }
    h[i] = x;
    return top;
}

/* What comes out when each new one climbs at most so many levels. */
static void climb(const MissionInput *in, int levels, char *out, size_t size)
{
    int32_t h[MISSION_INPUTS];
    int32_t taken[MISSION_INPUTS];
    int n = 0;
    for (int k = 1; k < in->count; k++) {
        int i = n++;
        for (int up = 0; up < levels && i > 0 && h[(i - 1) / 2] < in->v[k]; up++) {
            h[i] = h[(i - 1) / 2];
            i = (i - 1) / 2;
        }
        h[i] = in->v[k];
    }
    for (int k = 0; k < in->count - 1; k++) {
        taken[k] = take(h, &n);
    }
    tell_spaced(taken, in->count - 1, out, size);
}

OUTPUT(triagem_end) { climb(in, 0, out, size); }
OUTPUT(triagem_once) { climb(in, 1, out, size); }

static const Slip triagem_slips[] = {
    {triagem_end,
     {"Quem chega por último pode ser o mais urgente?", "Can the last to arrive be the most urgent?"},
     {"O novo fica no fim, mesmo sendo maior que o pai. Enquanto o pai for menor, troque os dois de lugar.",
      "The new one stays at the end, even when larger than its parent. While the parent is smaller, swap the two."}},
    {triagem_once,
     {"Depois de subir um nível, o novo pai ainda pode ser menor?", "After one level up, can the new parent still be smaller?"},
     {"O novo sobe só um nível. Troque o if por um while: ele sobe até achar um pai maior, ou chegar ao topo.",
      "The new one climbs a single level. Change the if for a while: it climbs until a larger parent, or the top."}},
};

static void triagem_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS + 1];
    int n = in_order(in, -1, false, v);
    snprintf(out, size, "%s", tell_english() ? "Arriving as " : "Chegam ");
    tell_values(out, size, LIST(in));
    tell_text(out, size, tell_english() ? ", they must leave from the largest: " : ", e devem sair do maior para o menor: ");
    tell_values(out, size, v, n);
    tell_text(out, size, ".");
}

/* --- the table ---------------------------------------------------------------- */

OUTPUT(no_route)
{
    (void)in;
    snprintf(out, size, "Custo: 99\n");
}

/* With only Manhattan distance and row-major tie breaking, the starter
 * always crosses the top row before descending the right edge. */
OUTPUT(greedy_path)
{
    snprintf(out, size, "Custo: %d\n", (int)(in->v[1] + in->v[2] + in->v[5] + in->v[8]));
}

static const Slip cost_slips[] = {
    {no_route, {"O que significa 99?", "What does 99 mean?"},
     {"A sala ainda não tem caminho. Guarde novo quando for menor que atual.",
      "There is no route yet. Keep novo when it is smaller than atual."}},
};
static const Slip star_slips[] = {
    {greedy_path, {"Dois caminhos de quatro passos custam o mesmo?", "Do two four-step paths cost the same?"},
     {"Seguir só a distância ignora os custos já pagos. Compare g + h. Mostre o custo real ao chegar.",
      "Distance alone ignores the cost paid so far. Compare g + h. Print the real cost on arrival."}},
};

OUTPUT(path_explain)
{
    snprintf(out, size, tell_english() ?
        "From 0, the first choices cost %d to the right and %d down. Update a tile whenever a cheaper route reaches it." :
        "Partindo de 0, ir à direita custa %d e descer custa %d. Atualize cada casa quando chegar por um caminho mais barato.",
        (int)in->v[1], (int)in->v[3]);
}

const Teaching index_teachings[INDEX_TEACHINGS] = {
    {"tabela",
     {"Uma tabela de espalhamento responde \"já vi este?\" quase sem procurar. O resto da divisão diz a gaveta. Se lá mora outra etiqueta, tente a gaveta seguinte.",
      "A hash table answers \"have I seen this?\" almost without searching. The remainder of a division tells the drawer. If another label lives there, try the next drawer."},
     {"Invariante: toda etiqueta já vista está na gaveta dela ou logo depois, sem gaveta vazia no meio. Por isso achar uma vazia prova que ela é nova.",
      "Invariant: every label seen is in its drawer or right after, with no empty one between. So finding an empty drawer proves it is new."},
     {"Comparar cada uma com todas as anteriores: sem memória extra, e mais curto. Com 20 etiquetas são até 190 comparações.",
      "Comparing each one with all the earlier ones: no extra memory, and shorter. With 20 labels that is up to 190 comparisons."},
     SLIPS(tabela_slips), tabela_explain, true},
    {"lista",
     {"Numa lista encadeada, cada item aponta para o próximo, e o último para NULL. Pôr um no meio é mudar dois ponteiros: o novo aponta para o seguinte, e o anterior para o novo.",
      "In a linked list, each item points at the next, and the last at NULL. Putting one in the middle changes two pointers: the new points at the following, and the previous at the new."},
     {"A lista já estava em ordem, e você ligou o novo entre o último menor e o primeiro que não é menor. Ninguém mais saiu do lugar.",
      "The list was in order, and you linked the new one between the last smaller and the first that is not. Nobody else moved."},
     {"struct Cano **p = &inicio; anda pelos próprios ponteiros. Some o caso especial do primeiro: *p = novo serve sempre.",
      "struct Cano **p = &inicio; walks along the pointers themselves. The special case of the first goes away: *p = novo always works."},
     SLIPS(lista_slips), lista_explain, true},
    {"arvore",
     {"Uma árvore é um nó com duas árvores menores. Por isso a função se escreve com ela mesma: pergunte a altura de cada lado, e responda por este nó. NULL é onde a conta para.",
      "A tree is a node with two smaller trees. So the function is written with itself: ask the height of each side, and answer for this node. NULL is where it stops."},
     {"Cada chamada confia que as de baixo estão certas, e NULL está certo: 0. Então o maior dos lados, mais 1 deste nível, também está.",
      "Each call trusts that the ones below are right, and NULL is right: 0. So the larger side, plus 1 for this level, is right too."},
     {"Andar por níveis com uma fila de nós: cada vez que um nível inteiro sai, some 1. É a mesma busca em largura dos mapas.",
      "Walking level by level with a queue of nodes: each time a whole level leaves, add 1. It is the same breadth-first search used on maps."},
     SLIPS(arvore_slips), arvore_explain, false},
    {"triagem",
     {"Um heap é uma árvore dentro de um vetor: os filhos de i são 2i + 1 e 2i + 2. Só uma regra: nenhum pai é menor que os filhos. O novo entra no fim e sobe enquanto for maior que o pai.",
      "A heap is a tree inside an array: i's children are 2i + 1 and 2i + 2. One rule only: no parent is smaller than its children. The new one enters at the end and climbs while larger than its parent."},
     {"A regra só podia quebrar entre o novo e o pai dele, e cada troca leva essa dúvida um nível acima. No topo não há pai: acabou.",
      "The rule could only break between the new one and its parent, and each swap takes that doubt one level up. At the top there is no parent: it is over."},
     {"Manter o vetor todo em ordem decrescente também serve: é um heap. Mas cada chegada empurra até n casas, não só uns níveis.",
      "Keeping the whole array in descending order works too: it is a heap. But each arrival pushes up to n cells, not just a few levels."},
     SLIPS(triagem_slips), triagem_explain, true},
    {"pesos",
     {"Dijkstra começa com custo zero na partida. Entre as casas descobertas, finalize a mais barata.",
      "Dijkstra starts at cost zero. Settle the cheapest discovered tile first."},
     {"Todos os custos são positivos. Um desvio por uma casa mais cara não melhora a que acabou de sair.",
      "All costs are positive. A detour via a more expensive tile cannot improve the one just settled."},
     {"Com custos iguais, compare com a fila da BFS.", "For equal costs, compare with the BFS queue."},
     SLIPS(cost_slips), path_explain, false},
    {"estrela",
     {"A* ordena por custo pago mais uma estimativa do que falta.", "A* orders by paid cost plus an estimate of what remains."},
     {"Cada passo custa pelo menos 1. Sem diagonais, linhas e colunas restantes dão um limite inferior.",
      "Each step costs at least 1. Without diagonals, remaining rows and columns give a lower bound."},
     {"Experimente h igual a zero e compare os passos com Dijkstra.", "Try h equal to zero and compare steps with Dijkstra."},
     SLIPS(star_slips), path_explain, false},
};
