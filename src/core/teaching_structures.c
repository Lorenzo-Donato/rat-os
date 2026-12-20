#include <stdio.h>
#include <string.h>

#include "core/teaching_parts.h"

/* What R-07 knows about Act 7, the data structures. */

/* --- apelido ------------------------------------------------------------------ */

/* What the starter does: it only tells "before" from "after". */
OUTPUT(apelido_no_zero)
{
    int32_t at = 0;
    char a[12];
    char b[12];
    int n = in->v[at++];
    for (int i = 0; i < n; i++) {
        a[i] = (char)in->v[at++];
    }
    a[n] = 0;
    n = in->v[at++];
    for (int i = 0; i < n; i++) {
        b[i] = (char)in->v[at++];
    }
    b[n] = 0;
    snprintf(out, size, "%d\n", strcmp(a, b) < 0 ? 1 : 2);
}

static const Slip apelido_slips[] = {
    {apelido_no_zero,
     {"E quando os dois nomes são iguais?", "And when the two names are the same?"},
     {"strcmp devolve 0 quando são iguais. O programa só separa antes de depois: falta imprimir 0 no empate.",
      "strcmp returns 0 when they are equal. The program only splits before from after: printing 0 on a tie is missing."}},
};

static void apelido_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t at = 0;
    char a[12];
    char b[12];
    int n = in->v[at++];
    for (int i = 0; i < n; i++) {
        a[i] = (char)in->v[at++];
    }
    a[n] = 0;
    n = in->v[at++];
    for (int i = 0; i < n; i++) {
        b[i] = (char)in->v[at++];
    }
    b[n] = 0;
    int i = 0;
    while (a[i] == b[i] && a[i] != 0) {
        i++;
    }
    if (a[i] == b[i]) {
        snprintf(out, size, tell_english() ? "The two names are equal: strcmp gives 0." : "Os dois nomes são iguais: strcmp dá 0.");
    } else if (a[i] == 0 || b[i] == 0) {
        snprintf(out, size, tell_english() ? "One name ends before the other: the shorter comes first."
                                           : "Um nome acaba antes do outro: o mais curto vem primeiro.");
    } else {
        snprintf(out, size, tell_english() ? "At letter %d they part: '%c' against '%c'."
                                           : "Na letra %d eles se separam: '%c' contra '%c'.", i + 1, a[i], b[i]);
    }
}

/* --- ficha -------------------------------------------------------------------- */

/* What the starter does: the dose reaches a copy of the rat. */
OUTPUT(ficha_copy)
{
    int32_t at = 0;
    int vida = in->v[at++];
    int fome = in->v[at++];
    int n = in->v[at++];
    for (int i = 0; i < n && at < in->count; i++) {
        at++; /* the dose changes the copy, not the rat */
    }
    snprintf(out, size, "Vida: %d Fome: %d\n", vida, fome);
}

static const Slip ficha_slips[] = {
    {ficha_copy,
     {"A função mudou a cópia ou o rato?", "Did the function change the copy or the rat?"},
     {"struct Rato copia = *r copia a ficha inteira. Use r->vida ou (*r).vida para mudar o rato.",
      "struct Rato copia = *r copies the whole record. Use r->vida or (*r).vida to change the rat."}},
};

static void ficha_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, tell_english() ? "The first dose was %d, but the life stayed %d: the function changed a copy."
                                       : "A primeira dose foi %d, mas a vida continuou %d: a função mudou uma cópia.",
             (int)in->v[3], (int)in->v[0]);
}

/* --- rede --------------------------------------------------------------------- */

/* What the starter does: room 0 is never marked, so a neighbour queues it
 * again and it is counted twice. */
OUTPUT(rede_zero_twice)
{
    int n = in->v[0];
    int seen[6] = {0};
    int pilha[36];
    int fim = 0;
    pilha[fim++] = 0;
    int salas = 1;
    while (fim > 0) {
        int r = pilha[--fim];
        for (int j = 0; j < n; j++) {
            if (in->v[1 + r * n + j] == 1 && !seen[j]) {
                seen[j] = 1;
                pilha[fim++] = j;
                salas++;
            }
        }
    }
    snprintf(out, size, "Salas: %d\n", salas);
}

static const Slip rede_slips[] = {
    {rede_zero_twice,
     {"A sala 0 também entra na pilha?", "Does room 0 enter the stack too?"},
     {"Ela nunca foi marcada, então um vizinho a põe de novo na pilha e ela conta duas vezes. Marque visto[0] = 1 antes do laço.",
      "It was never marked, so a neighbour pushes it again and it is counted twice. Mark seen[0] = 1 before the loop."}},
};

static void rede_explain(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int seen[6] = {0};
    int pilha[6];
    int fim = 0;
    pilha[fim++] = 0;
    seen[0] = 1;
    int salas = 0;
    while (fim > 0) {
        int r = pilha[--fim];
        salas++;
        for (int j = 0; j < n; j++) {
            if (in->v[1 + r * n + j] == 1 && !seen[j]) {
                seen[j] = 1;
                pilha[fim++] = j;
            }
        }
    }
    snprintf(out, size, tell_english() ? "Room 0 is the first in the stack, so it must be marked too: %d rooms are reachable."
                                       : "A sala 0 é a primeira da pilha, então também precisa ser marcada: %d salas são alcançáveis.",
             salas);
}

/* --- pilha -------------------------------------------------------------------- */

/* The first command out of order; with any_close, a close only needs
 * something open, whatever it is. */
static int wrong_valve(const MissionInput *in, bool any_close)
{
    int32_t open[MISSION_INPUTS];
    int depth = 0;
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] > 0) {
            open[depth++] = in->v[i];
        } else if (depth == 0 || (!any_close && open[depth - 1] != -in->v[i])) {
            return i;
        } else {
            depth--;
        }
    }
    return 0;
}

OUTPUT(pilha_none) { (void)in; snprintf(out, size, "Erro: 0\n"); }
OUTPUT(pilha_any) { snprintf(out, size, "Erro: %d\n", wrong_valve(in, true)); }
OUTPUT(pilha_index) { snprintf(out, size, "Erro: %d\n", wrong_valve(in, false) - 1); }

static const Slip pilha_slips[] = {
    {pilha_none,
     {"O que o programa faz quando x é negativo?", "What does the program do when x is negative?"},
     {"Nenhum erro é visto: falta o caso de fechar. Compare -x com pilha[topo - 1], e depois tire do topo.",
      "No mistake is seen: the closing case is missing. Compare -x with pilha[topo - 1], and then take it off the top."}},
    {pilha_any,
     {"Basta haver uma válvula aberta, ou tem de ser aquela?", "Is any open valve enough, or must it be that one?"},
     {"O programa só confere se há alguma aberta. O número do topo também precisa ser o que está fechando.",
      "The program only checks that something is open. The number on top must also be the one being closed."}},
    {pilha_index,
     {"O primeiro comando é o de posição 0 ou 1?", "Is the first command at position 0 or 1?"},
     {"O lugar está certo, contado a partir de 0. O pedido conta a partir de 1.", "The place is right, counted from 0. The request counts from 1."}},
};

static void pilha_explain(const MissionInput *in, char *out, size_t size)
{
    const int wrong = wrong_valve(in, false);
    if (wrong == 0) {
        snprintf(out, size, "%s", tell_english() ? "Each -k closes the valve on top. No mistake: 0." : "Cada -k fecha a válvula do topo. Nenhum erro: 0.");
        return;
    }
    snprintf(out, size, tell_english() ? "Command %d is %d, and valve %d is not the one on top." : "O comando %d é %d, e a válvula %d não é a do topo.",
             wrong, (int)in->v[wrong], -(int)in->v[wrong]);
}

/* --- fila --------------------------------------------------------------------- */

/* Who leaves, in order. Counted from first. */
static int leaving(const MissionInput *in, int first, int32_t *gone)
{
    int n = 0;
    for (int round = 1; round <= 5; round++) {
        for (int i = 1; i < in->count; i++) {
            if (in->v[i] == round) {
                gone[n++] = i - 1 + first;
            }
        }
    }
    return n;
}

OUTPUT(fila_arrival)
{
    int32_t v[MISSION_INPUTS];
    for (int i = 0; i < in->count - 1; i++) {
        v[i] = i + 1;
    }
    tell_spaced(v, in->count - 1, out, size);
}

OUTPUT(fila_zero)
{
    int32_t v[MISSION_INPUTS];
    tell_spaced(v, leaving(in, 0, v), out, size);
}

OUTPUT(fila_last)
{
    int32_t v[MISSION_INPUTS];
    int n = leaving(in, 1, v);
    tell_spaced(v + n - 1, 1, out, size);
}

static const Slip fila_slips[] = {
    {fila_arrival,
     {"Quem queria 2 bytes e recebeu 1 já pode ir embora?", "Can a rat that wanted 2 bytes and got 1 leave already?"},
     {"Todos saem na ordem em que chegaram. Quem ainda quer mais precisa voltar ao fim: fila[fim] = r; fim++;",
      "Everyone leaves in the order they came. Whoever wants more must go back to the end: fila[fim] = r; fim++;"}},
    {fila_zero,
     {"O primeiro rato é o 0 ou o 1?", "Is the first rat number 0 or 1?"},
     {"A ordem está certa, mas os ratos são contados a partir de 1.", "The order is right, but rats are counted from 1."}},
    {fila_last,
     {"Quantos ratos precisam aparecer na resposta?", "How many rats must show in the answer?"},
     {"Só o último foi mostrado. Mostre cada rato na hora em que ele vai embora.", "Only the last one was shown. Print each rat at the moment it leaves."}},
};

static void fila_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    int n = leaving(in, 1, v);
    snprintf(out, size, "%s", tell_english() ? "They want " : "Eles querem ");
    tell_values(out, size, LIST(in));
    tell_text(out, size, tell_english() ? ". With 1 at a time, they leave like this: " : ". Com 1 por vez, saem assim: ");
    tell_values(out, size, v, n);
    tell_text(out, size, ".");
}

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

const Teaching structure_teachings[STRUCTURE_TEACHINGS] = {
    {"apelido",
     {"Um texto em C é um vetor de char com um 0 no fim. As funções de texto procuram esse 0 para saber onde ele acaba: por isso a[letras] = 0 é parte do nome, não um detalhe.",
      "A text in C is a char array with a 0 at the end. Text functions look for that 0 to know where it ends: so a[letters] = 0 is part of the name, not a detail."},
     {"strcmp percorre os dois textos ao mesmo tempo: na primeira letra diferente, devolve a diferença entre elas; se um acaba antes, o mais curto vem primeiro; se nada difere, devolve 0.",
      "strcmp walks both texts at once: at the first different letter it returns their difference; if one ends first, the shorter comes first; if nothing differs, it returns 0."},
     {"Comparar letra a letra à mão dá o mesmo, e mostra a regra: enquanto a[i] == b[i] e a[i] != 0, avance; depois compare a[i] com b[i], lembrando que o 0 é a menor letra de todas.",
      "Comparing letter by letter by hand gives the same, and shows the rule: while a[i] == b[i] and a[i] != 0, go on; then compare a[i] with b[i], remembering that 0 is the smallest letter of all."},
     SLIPS(apelido_slips), apelido_explain, false},
    {"ficha",
     {"Uma struct junta campos que andam juntos, como a vida e a fome de um rato. Ela passa a uma função como um int: por valor, copiada. Para a função mudar a original, passe o endereço e use ->.",
      "A struct keeps together fields that belong together, like a rat's life and hunger. It goes to a function like an int: by value, copied. For the function to change the original, pass the address and use ->."},
     {"Invariante: a ficha impressa é a do rato que tomou as doses. A função copiou a ficha para uma variável local e mudou a cópia.",
      "Invariant: the printed record is of the rat that took the doses. The function copied the record into a local and changed the copy."},
     {"Sem função: r.vida += dose; direto no laço. Ou cure os campos separados: void cura(int *vida, int *fome, int dose).",
      "Without a function: r.vida += dose; right in the loop. Or take the fields apart: void cura(int *vida, int *fome, int dose)."},
     SLIPS(ficha_slips), ficha_explain, false},
    {"rede",
     {"DFS usa uma pilha. Empilhe a origem. Tire a última sala, marque cada vizinha nova ao empilhar e repita até esvaziar.",
      "DFS uses a stack. Push the start. Pop the last room, mark each new neighbour on push and repeat until empty."},
     {"Uma sala marcada nunca entra duas vezes. A origem também precisa de marca, pois pode haver um caminho de volta.",
      "A marked room never enters twice. Mark the start too, because a path may return to it."},
     {"Depois de estudar filas, tente BFS. Retire a primeira sala em vez da última para visitar por distância.",
      "After learning queues, try BFS. Take the first room instead of the last to visit by distance."},
     SLIPS(rede_slips), rede_explain, false},
    {"pilha",
     {"Numa pilha, o último a entrar é o primeiro a sair. Um vetor e um contador bastam: topo diz quantos há, e também onde entra o próximo. Antes de tirar, confira se há algum.",
      "In a stack, the last one in is the first one out. An array and a counter are enough: topo says how many there are, and also where the next goes. Before taking one, check there is any."},
     {"Invariante: pilha[0] até pilha[topo - 1] são as válvulas abertas, da mais antiga à mais nova. Só a do topo pode fechar, então basta olhar uma casa.",
      "Invariant: pilha[0] to pilha[topo - 1] are the open valves, oldest to newest. Only the top one may close, so looking at one cell is enough."},
     {"Recursão: a própria pilha de chamadas lembra quem está aberto. Cada válvula é uma chamada, que só termina quando ela fecha.",
      "Recursion: the call stack itself remembers what is open. Each valve is a call, which only ends when it closes."},
     SLIPS(pilha_slips), pilha_explain, true},
    {"fila",
     {"Numa fila, o primeiro a entrar é o primeiro a sair. Dois índices num vetor: inicio é quem sai agora, e fim é onde o próximo entra. Está vazia quando os dois são iguais.",
      "In a queue, the first one in is the first one out. Two indices in an array: inicio is who leaves now, and fim is where the next enters. It is empty when both are equal."},
     {"Invariante: de inicio até fim - 1 estão os ratos que ainda querem ração, na ordem certa. Cada volta entrega 1 byte, então um dia a fila esvazia.",
      "Invariant: from inicio to fim - 1 are the rats that still want food, in the right order. Each turn hands out 1 byte, so one day the queue empties."},
     {"Sem fila: na rodada 1 saem os que queriam 1, na 2 os que queriam 2... Dois laços bastam, porque todos recebem igual.",
      "Without a queue: in round 1 leave those who wanted 1, in 2 those who wanted 2... Two loops do, because all get the same."},
     SLIPS(fila_slips), fila_explain, true},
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
