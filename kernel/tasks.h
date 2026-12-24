#ifndef TASKS_H
#define TASKS_H

#include <stdbool.h>

/* @pt O que já está rodando vira a tarefa 0. A cada batida do relógio, o */
/* @pt processador pode passar para outra. */
/* @en What is already running becomes task 0. At each tick of the clock, the */
/* @en processor may go on to another. */
void tasks_start(void);

/* @pt Uma tarefa nova, com a sua própria pilha. routine não pode voltar. */
/* @pt Devolve o número dela, ou -1 se não deu. */
/* @en A new task, with a stack of its own. routine must not return. */
/* @en Returns its number, or -1 if it could not be done. */
int task_new(void (*routine)(void));

/* @pt O número de quem chama. */
/* @en The number of the caller. */
int task_me(void);

void task_sleep(unsigned ticks);

#endif
