/* Slips and texts of act 11 on tasks. */
#include <stdio.h>

#include "core/kernel_tasks.h"
#include "core/teaching_parts.h"

/* --- prepara ------------------------------------------------------------------ */

OUTPUT(prepara_short) { task_stack(in, STACK_SHORT, out, size); }
OUTPUT(prepara_swapped) { task_stack(in, STACK_SWAPPED, out, size); }
OUTPUT(prepara_top) { task_stack(in, STACK_TOP, out, size); }

static const Slip prepara_slips[] = {
    {prepara_short,
     {"O que o kernel tira da pilha antes de voltar para a tarefa?", "What does the kernel take off the stack before going back to the task?"},
     {"Ele tira 8 registradores e 2 números antes dos três que a CPU quer. Sem os GUARDADOS zeros, tiraria lixo e pularia para um endereço qualquer.",
      "It takes 8 registers and 2 numbers before the three the CPU wants. Without the GUARDADOS zeros, it would take garbage and jump to any address."}},
    {prepara_swapped,
     {"Qual dos dois a CPU tira primeiro?", "Which of the two does the CPU take first?"},
     {"rotina e CODIGO trocaram de lugar. O último empilhado é o primeiro a sair: a CPU tira o endereço, depois o segmento, depois LIGADAS.",
      "rotina and CODIGO traded places. The last one pushed is the first to leave: the CPU takes the address, then the segment, then LIGADAS."}},
    {prepara_top,
     {"Onde a pilha está depois de empilhar?", "Where is the stack after pushing?"},
     {"Os números estão certos, mas você devolveu o topo de antes. O kernel precisa do endereço do último gravado, 13 lugares abaixo.",
      "The numbers are right, but you returned the old top. The kernel needs the address of the last one written, 13 places below."}},
};

static void prepara_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, tell_english() ? "3 numbers for the CPU and %d zeros: %d places. The routine is at %X."
                                       : "3 números da CPU e %d zeros: %d lugares. A rotina está em %X.",
             STACK_KEPT, STACK_FRAME, (unsigned)in->v[1]);
}

/* --- proxima ------------------------------------------------------------------ */

static void next_output(const MissionInput *in, NextHabit habit, char *out, size_t size)
{
    snprintf(out, size, "%d\n", task_next(in, habit));
}

OUTPUT(proxima_blind) { next_output(in, NEXT_BLIND, out, size); }
OUTPUT(proxima_first) { next_output(in, NEXT_FIRST, out, size); }
OUTPUT(proxima_no_wrap) { next_output(in, NEXT_NO_WRAP, out, size); }
OUTPUT(proxima_no_wake) { next_output(in, NEXT_NO_WAKE, out, size); }

static const Slip proxima_slips[] = {
    {proxima_blind,
     {"A tarefa seguinte pode rodar agora?", "Can the following task run now?"},
     {"Ela pode estar dormindo ou já ter terminado. Olhe o estado de cada uma e siga até achar uma que sirva.",
      "It may be asleep or have ended. Look at the state of each one and go on until one will do."}},
    {proxima_first,
     {"Quando chega a vez da última tarefa?", "When does the last task get its turn?"},
     {"Procurando sempre desde a tarefa 0, ela ganha todas as vezes e as outras passam fome. Comece em atual + 1.",
      "Always looking from task 0 on, it wins every time and the others starve. Start at atual + 1."}},
    {proxima_no_wrap,
     {"Quem vem depois da última?", "Who comes after the last one?"},
     {"A busca parou no fim do vetor. (atual + k) % n dá a volta, como numa fila circular.",
      "The search stopped at the end of the array. (atual + k) % n goes around, as in a circular queue."}},
    {proxima_no_wake,
     {"Quem acorda uma tarefa que dorme?", "Who wakes a task that sleeps?"},
     {"Só você. Se acorda <= agora, a hora dela chegou, e ela serve como uma PRONTA.",
      "Only you. If acorda <= agora, its time has come, and it will do like one that is PRONTA."}},
};

static void proxima_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0], current = (int)in->v[1];
    snprintf(out, size, tell_english() ? "%d tasks, tick %d: the search starts at %d and ends at %d."
                                       : "%d tarefas, batida %d: a busca começa na %d e acaba na %d.",
             n, (int)in->v[2], (current + 1) % n, current);
}

const Teaching ktask_teachings[KTASK_TEACHINGS] = {
    {"prepara",
     {"Uma tarefa é uma pilha. Quando o relógio interrompe, tudo o que ela fazia fica guardado ali; voltar com outra pilha é continuar outra tarefa. Uma tarefa nova nunca foi interrompida, então a pilha dela é montada à mão.",
      "A task is a stack. When the clock interrupts, all it was doing is kept there; going back with another stack is going on with another task. A new task was never interrupted, so its stack is made by hand."},
     {"A volta da interrupção tira os números na ordem inversa. Os zeros vão para os registradores, e a CPU acha rotina como se fosse o lugar onde parou.",
      "Returning from the interrupt takes the numbers in reverse order. The zeros go to the registers, and the CPU finds rotina as if it were the place where it stopped."},
     {"Desça de uma vez, com uint32_t *p = topo - 13, e grave p[10], p[11] e p[12] pelo índice. Uma struct com esses campos também serve.",
      "Go down at once, with uint32_t *p = topo - 13, and write p[10], p[11] and p[12] by index. A struct with those fields will do too."},
     SLIPS(prepara_slips), prepara_explain, true},
    {"proxima",
     {"Há um processador e várias tarefas. Nenhuma cede a vez: o relógio a toma, 100 vezes por segundo, e uma função sua decide quem continua. De tão rápido, parece que rodam juntas.",
      "There is one processor and several tasks. None gives up its turn: the clock takes it, 100 times per second, and a function of yours decides who goes on. It is so fast that they seem to run together."},
     {"Quem acabou de rodar vira o último da busca. Entre duas vezes da mesma tarefa, todas as outras prontas tiveram a sua: ninguém passa fome.",
      "The one that just ran becomes the last of the search. Between two turns of the same task, all the others that are ready had theirs: nobody starves."},
     {"Dê prioridades: procure primeiro entre as mais urgentes. Mas cuide de quem espera, ou a fome volta. Digite kernel na mesa e veja os ratos correrem.",
      "Give priorities: look first among the most urgent. But mind those who wait, or starvation comes back. Type kernel at the desk and see the rats run."},
     SLIPS(proxima_slips), proxima_explain, true},
};
