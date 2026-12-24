/* @pt As tarefas: cada uma tem uma pilha, e a pilha guarda tudo o que ela */
/* @pt estava fazendo. Trocar de tarefa é voltar da interrupção com outra. */
/* @en Tasks: each one has a stack, and the stack keeps all that it was doing. */
/* @en Changing tasks is returning from the interrupt with another one. */
#include "tasks.h"

#include "clock.h"
#include "cpu.h"
#include "interrupts.h"
#include "memory.h"
#include "tarefas.h"

enum { MOST = 8, PAGE_NUMBERS = 4096 / 4 };

static Tarefa tasks[MOST];
static const void *stacks[MOST];
static int count = 1;
static volatile int current;

/* @pt Guarda a pilha de quem parou e devolve a de quem continua. */
/* @en Keeps the stack of who stopped and returns that of who goes on. */
static const void *change(const void *stack)
{
    int next = proxima(tasks, count, current, clock_ticks());
    if (next < 0 || next >= count) {
        return stack;
    }
    stacks[current] = stack;
    current = next;
    tasks[next].estado = PRONTA;
    return stacks[next];
}

void tasks_start(void)
{
    interrupts_change(change);
}

int task_new(void (*routine)(void))
{
    uint32_t *stack = count < MOST ? memory_page() : 0;
    if (stack == 0) {
        return -1;
    }
    uint32_t *ready = prepara(stack + PAGE_NUMBERS, (uint32_t)routine);
    if (ready == 0) {
        return -1;
    }
    uint32_t before = cpu_lock();
    tasks[count] = (Tarefa){PRONTA, 0};
    stacks[count] = ready;
    int number = count++;
    cpu_unlock(before);
    return number;
}

int task_me(void)
{
    return current;
}

void task_sleep(unsigned ticks)
{
    volatile Tarefa *me = &tasks[current];
    uint32_t before = cpu_lock();
    me->acorda = clock_ticks() + ticks;
    me->estado = DORMINDO;
    cpu_unlock(before);
    while (me->estado == DORMINDO) {
        cpu_sleep();
    }
}
