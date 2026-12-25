/* @pt A paginação: o processador troca cada endereço por outro, com as */
/* @pt tabelas que as suas funções montam. */
/* @en Paging: the processor trades each address for another, with the tables */
/* @en your functions build. */
#include "paging.h"

#include "cpu.h"
#include "interrupts.h"
#include "memory.h"
#include "paginacao.h"

/* @pt O código e os textos ficam entre 1 MiB e kernel_data (kernel.ld). */
/* @en The code and the texts are between 1 MiB and kernel_data (kernel.ld). */
enum { KERNEL = 0x100000 };
extern char kernel_data[];

static uint32_t *directory;
static bool on;

uint32_t nova(void)
{
    uint32_t *page = memory_page();
    for (int i = 0; page != 0 && i < ITENS; i++) {
        page[i] = 0;
    }
    return (uint32_t)page;
}

uint32_t *abre(uint32_t item)
{
    return (uint32_t *)(item & ~(uint32_t)(PAGINA - 1));
}

/* @pt O processador não achou uma página. O endereço tocado está em CR2. */
/* @en The processor did not find a page. The address touched is in CR2. */
static bool fix(uint32_t error)
{
    return falta(directory, cpu_touched(), (int)error);
}

int paging_start(void)
{
    int count = 0;
    directory = abre(nova());
    if (directory == 0) {
        return 0;
    }
    for (uint32_t at = PAGINA; at < memory_end(); at += PAGINA) {
        bool fixed = at >= KERNEL && at < (uint32_t)kernel_data;
        if (!mapeia(directory, at, at, fixed ? 0 : ESCRITA)) {
            return 0;
        }
        count++;
    }
    interrupts_fault(fix);
    cpu_paging(directory);
    on = true;
    return count;
}

bool paging_grows(void)
{
    return on && falta(directory, HEAP_INICIO, 0);
}

uint32_t paging_physical(uint32_t address)
{
    return on ? traduz(directory, address) : SEM_PAGINA;
}
