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
      "struct Rat copy = *r copies the whole record. Use r->hp or (*r).hp to change the rat."}},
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
      "No mistake is seen: the closing case is missing. Compare -x with stack[top - 1], and then take it off the top."}},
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
      "Everyone leaves in the order they came. Whoever wants more must go back to the end: queue[tail] = r; tail++;"}},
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
      "Without a function: r.hp += dose; right in the loop. Or take the fields apart: void heal(int *hp, int *hunger, int dose)."},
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
      "In a stack, the last one in is the first one out. An array and a counter are enough: top says how many there are, and also where the next goes. Before taking one, check there is any."},
     {"Invariante: pilha[0] até pilha[topo - 1] são as válvulas abertas, da mais antiga à mais nova. Só a do topo pode fechar, então basta olhar uma casa.",
      "Invariant: stack[0] to stack[top - 1] are the open valves, oldest to newest. Only the top one may close, so looking at one cell is enough."},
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
};
