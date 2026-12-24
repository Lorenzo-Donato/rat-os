#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stdint.h>

enum { GREEN = 0x0A, AMBER = 0x0E, WHITE = 0x0F };

/* @pt O que se grava neste endereço aparece no monitor. */
/* @en What is written at this address shows on the monitor. */
extern uint16_t *const screen;

void console_clear(void);

/* @pt Se rola já sobe as linhas. Limpa a tela. */
/* @en Whether rola moves the rows up yet. Clears the screen. */
bool console_scrolls(void);

/* @pt Escrevem a partir do cursor. Se a tela acabou, ela rola. */
/* @en They write from the cursor on. If the screen has ended, it scrolls. */
void say(const char *s, int color);
void say_number(uint32_t n, int base);

/* @pt Volta uma célula e a limpa. */
/* @en Goes back one cell and wipes it. */
void console_erase(void);

/* @pt Manda uma cópia da tela pela porta serial. */
/* @en Sends a copy of the screen through the serial port. */
void console_mirror(void);

#endif
