#ifndef DISK_H
#define DISK_H

#include <stdbool.h>
#include <stdint.h>

/* @pt Lê setores do primeiro disco. O kernel e o carregador usam esta mesma */
/* @pt função. false: o disco não respondeu, ou pedido ainda não existe. */
/* @en Reads sectors from the first disk. The kernel and the loader use this */
/* @en same function. false: the disk did not answer, or there is no pedido yet. */
bool disk_read(uint32_t sector, int count, void *to);

#endif
