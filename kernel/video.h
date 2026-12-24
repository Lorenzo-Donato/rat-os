#ifndef VIDEO_H
#define VIDEO_H

#include <stdint.h>

/* @pt A tela de texto da VGA: 25 linhas de 80 células. */
/* @en The VGA text screen: 25 rows of 80 cells. */
enum { COLUNAS = 80, LINHAS = 25 };

/* @pt Estas três são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These three are yours: they came from the missions of act 11 of RatStudio. */
uint16_t celula(char c, int cor);
int escreve(uint16_t *tela, int pos, const char *s, int cor);
void numero(unsigned n, int base, char *out);

#endif
