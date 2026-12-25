#ifndef PAGING_H
#define PAGING_H

#include <stdbool.h>
#include <stdint.h>

/* @pt Liga a paginação. Cada endereço do kernel continua a valer o mesmo, */
/* @pt menos o 0, que deixa de existir; o código vira só de leitura. Devolve */
/* @pt quantas páginas mapeou, ou 0 se mapeia ainda não existe. */
/* @en Turns paging on. Each address of the kernel is still worth the same, */
/* @en except 0, which no longer exists; the code becomes read-only. Returns how */
/* @en many pages it mapped, or 0 if mapeia is not there yet. */
int paging_start(void);

/* @pt Se um endereço do heap ganha a sua página quando alguém o toca. */
/* @en Whether an address of the heap gets its page when someone touches it. */
bool paging_grows(void);

/* @pt O endereço físico, ou SEM_PAGINA. */
/* @en The physical address, or SEM_PAGINA. */
uint32_t paging_physical(uint32_t address);

#endif
