#ifndef DISCO_H
#define DISCO_H

#include <stdint.h>

/* @pt O que o disco precisa ouvir para ler: quantos setores de 512 bytes, o */
/* @pt número do primeiro, de 28 bits, partido em quatro, e a ordem. Os 4 bits */
/* @pt de cima do número vão na unidade, junto com MODO_LBA. */
/* @en What the disk needs to hear in order to read: how many sectors of 512 */
/* @en bytes, the number of the first, 28 bits long, split in four, and the */
/* @en order. The top 4 bits of the number go in unidade, along with MODO_LBA. */
typedef struct {
    uint8_t quantos;
    uint8_t baixo;
    uint8_t meio;
    uint8_t alto;
    uint8_t unidade;
    uint8_t ordem;
} Pedido;
enum { SETOR = 512, MODO_LBA = 0xE0, LER = 0x20 };

/* @pt Um pedaço de um programa ELF: na_memoria bytes em endereco. Os primeiros */
/* @pt no_arquivo vêm do arquivo, a partir de inicio; os outros são zero. */
/* @en A stretch of an ELF program: na_memoria bytes at endereco. The first */
/* @en no_arquivo come from the file, from inicio on; the others are zero. */
typedef struct {
    uint32_t tipo;
    uint32_t inicio;
    uint32_t endereco;
    uint32_t fisico;
    uint32_t no_arquivo;
    uint32_t na_memoria;
    uint32_t opcoes;
    uint32_t alinhamento;
} Segmento;
enum { CARREGAR = 1 };

/* @pt Estas são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These are yours: they came from the missions of act 11 of RatStudio. */
void pedido(Pedido *p, uint32_t setor, int quantos);
int carrega(const char *arquivo, const Segmento *segmentos, int n, char *memoria);

#endif
