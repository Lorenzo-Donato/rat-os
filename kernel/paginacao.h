#ifndef PAGINACAO_H
#define PAGINACAO_H

#include <stdbool.h>
#include <stdint.h>

#include "memoria.h"

/* @pt Um diretório tem 1024 itens, e cada um leva a uma tabela de 1024 */
/* @pt páginas. O endereço de 32 bits diz o caminho: 10 bits para o diretório, */
/* @pt 10 para a tabela e 12 para o lugar dentro da página. */
/* @en A directory has 1024 items, and each leads to a table of 1024 pages. The */
/* @en 32-bit address tells the way: 10 bits for the directory, 10 for the */
/* @en table and 12 for the place inside the page. */
enum { ITENS = 1024 };

/* @pt Os 12 bits de baixo de um item são opções: há algo ali, pode gravar. */
/* @en The low 12 bits of an item are options: something is there, may write. */
enum { PRESENTE = 1, ESCRITA = 2 };

/* @pt O que traduz devolve quando não há página. */
/* @en What traduz returns when there is no page. */
#define SEM_PAGINA 0xFFFFFFFFu

/* @pt Onde o heap mora: 1 MiB de endereços que a máquina nem tem. */
/* @en Where the heap lives: 1 MiB of addresses the machine does not even have. */
#define HEAP_INICIO 0xC0000000u
#define HEAP_FIM 0xC0100000u

/* @pt O kernel empresta estas duas. nova devolve o endereço de uma página */
/* @pt zerada, ou 0 se acabaram; abre leva de um item do diretório à tabela. */
/* @en The kernel lends these two. nova returns the address of a zeroed page, or */
/* @en 0 if there are none left; abre goes from an item of the directory to its */
/* @en table. */
uint32_t nova(void);
uint32_t *abre(uint32_t item);

/* @pt Estas são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These are yours: they came from the missions of act 11 of RatStudio. */
bool mapeia(uint32_t *diretorio, uint32_t endereco, uint32_t fisico, int opcoes);
uint32_t traduz(uint32_t *diretorio, uint32_t endereco);
bool falta(uint32_t *diretorio, uint32_t endereco, int erro);

#endif
