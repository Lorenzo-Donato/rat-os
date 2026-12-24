#ifndef MEMORIA_H
#define MEMORIA_H

#include <stdint.h>

/* @pt Um pedaço da memória, como o Multiboot o descreve. */
/* @en A stretch of memory, as Multiboot describes it. */
typedef struct {
    uint32_t inicio;
    uint32_t tamanho;
    uint32_t tipo;
} Regiao;

enum { LIVRE = 1, PAGINA = 4096 };

/* @pt Vem antes de cada bloco do heap. tamanho não conta o cabeçalho. */
/* @en Comes before each block of the heap. tamanho leaves the header out. */
typedef struct {
    int tamanho;
    int livre;
} Cabecalho;

/* @pt Estas são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These are yours: they came from the missions of act 11 of RatStudio. */
int paginas(const Regiao *regioes, int n);
int quadro(uint8_t *mapa, int total);
void *kmalloc(Cabecalho *primeiro, char *fim, int bytes);
void kfree(Cabecalho *primeiro, char *fim, void *p);

#endif
