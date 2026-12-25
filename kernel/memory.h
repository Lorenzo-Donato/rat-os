#ifndef MEMORY_H
#define MEMORY_H

#include <stdbool.h>

#include "multiboot.h"

/* @pt Lê o mapa e separa as páginas depois do kernel. Devolve quantas */
/* @pt páginas livres a máquina tem. */
/* @en Reads the map and sets aside the pages after the kernel. Returns how */
/* @en many free pages the machine has. */
int memory_start(const BootInfo *info);

/* @pt Uma página inteira, ou 0. */
/* @en A whole page, or 0. */
void *memory_page(void);
int memory_pages_used(void);

/* @pt O endereço logo depois da última página que o kernel empresta. */
/* @en The address right after the last page the kernel lends. */
uint32_t memory_end(void);

/* @pt O heap passa a ser este pedaço. Com start 0, não há heap. */
/* @en The heap becomes this stretch. With start 0, there is no heap. */
void memory_heap_start(void *start, int bytes);

/* @pt O heap do kernel; take devolve 0 quando não cabe. */
/* @en The kernel's heap; take returns 0 when it does not fit. */
bool memory_heap(void);
void *memory_take(int bytes);
void memory_give(void *p);
int memory_left(void);

#endif
