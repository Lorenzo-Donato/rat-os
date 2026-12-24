#ifndef TAREFAS_H
#define TAREFAS_H

#include "aparelhos.h"

/* @pt Uma tarefa DORMINDO pode voltar a partir da batida acorda. */
/* @en A task that is DORMINDO may come back from tick acorda on. */
enum { PRONTA, DORMINDO, TERMINADA };
typedef struct {
    int estado;
    unsigned acorda;
} Tarefa;

/* @pt O que a CPU guarda dela mesma quando a interrompem, com as */
/* @pt interrupções ligadas. Abaixo vêm 10 números: código de erro, número */
/* @pt da interrupção e 8 registradores. */
/* @en What the CPU keeps of itself when it is interrupted, with interrupts */
/* @en on. Below come 10 numbers: error code, interrupt number and 8 */
/* @en registers. */
enum { LIGADAS = 0x202, GUARDADOS = 10 };

/* @pt Estas são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These are yours: they came from the missions of act 11 of RatStudio. */
uint32_t *prepara(uint32_t *topo, uint32_t rotina);
int proxima(const Tarefa *tarefas, int n, int atual, unsigned agora);

#endif
