#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdbool.h>
#include <stdint.h>

/* @pt As linhas por onde os aparelhos chamam o processador. */
/* @en The lines on which devices call the processor. */
enum { LINE_CLOCK = 0, LINE_KEYBOARD = 1, LINES = 16 };

/* @pt Monta a tabela. Daqui em diante, um erro do processador vira pânico. */
/* @pt Devolve false, sem mudar nada, se entrada ainda não preenche a tabela. */
/* @en Builds the table. From here on, a processor error becomes a panic. */
/* @en Returns false, changing nothing, if entrada does not fill the table yet. */
bool interrupts_start(void);

/* @pt Liga uma linha a quem a atende. */
/* @en Connects a line to what answers it. */
void interrupts_on(int line, void (*handler)(void));

/* @pt A cada batida do relógio, change recebe a pilha interrompida e devolve */
/* @pt aquela com que se volta: a mesma, ou a de outra tarefa. */
/* @en At each tick of the clock, change gets the interrupted stack and returns */
/* @en the one to go back with: the same, or that of another task. */
void interrupts_change(const void *(*change)(const void *stack));

/* @pt Quando falta uma página, fix tenta resolver. true: o processador repete */
/* @pt a instrução; false: pânico. */
/* @en When a page is missing, fix tries to solve it. true: the processor */
/* @en repeats the instruction; false: panic. */
void interrupts_fault(bool (*fix)(uint32_t error));

#endif
