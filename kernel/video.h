#ifndef VIDEO_H
#define VIDEO_H

#include <stdint.h>

/* @pt A tela de texto da VGA: 25 linhas de 80 células. */
/* @en The VGA text screen: 25 rows of 80 cells. */
enum { COLUNAS = 80, LINHAS = 25 };

/* @pt A cor do pânico: branco no vermelho. */
/* @en The color of panic: white on red. */
enum { PANICO = 0x4F };

/* @pt Estas são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These are yours: they came from the missions of act 11 of RatStudio. */
uint16_t celula(char c, int cor);
int escreve(uint16_t *tela, int pos, const char *s, int cor);
void numero(unsigned n, int base, char *out);
void rola(uint16_t *tela, int cor);
void panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha);

#endif
