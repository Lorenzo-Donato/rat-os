#ifndef APARELHOS_H
#define APARELHOS_H

#include <stdbool.h>
#include <stdint.h>

/* @pt Para onde o processador vai quando algo o interrompe. Os 32 bits do */
/* @pt endereço ficam partidos em dois: os de baixo e os de cima. */
/* @en Where the processor goes when something interrupts it. The 32 bits of */
/* @en the address are split in two: the low ones and the high ones. */
typedef struct {
    uint16_t baixo;
    uint16_t seletor;
    uint16_t tipo;
    uint16_t alto;
} Entrada;

/* @pt O segmento do código do kernel; e uma entrada presente, de 32 bits, que */
/* @pt chega com as interrupções desligadas. */
/* @en The segment of the kernel's code; and an entry that is present, 32-bit, */
/* @en and arrives with interrupts off. */
enum { CODIGO = 0x08, INTERRUPCAO = 0x8E00 };

/* @pt O relógio bate 100 vezes por segundo. */
/* @en The clock ticks 100 times per second. */
enum { BATIDAS = 100 };

/* @pt O teclado manda o número da tecla; ao soltar, o mesmo com o bit 7 aceso. */
/* @pt A letra da tecla n é TECLADO[n]; SEM_LETRA marca Ctrl, Esc e outras. */
/* @en The keyboard sends the number of the key; on release, the same with bit 7 */
/* @en lit. The letter of key n is TECLADO[n]; SEM_LETRA marks Ctrl, Esc and others. */
enum { SHIFT_ESQUERDO = 42, SHIFT_DIREITO = 54, TECLAS = 58, SOLTOU = 0x80, SEM_LETRA = '#' };
#define TECLADO "##1234567890-=##qwertyuiop[]\n#asdfghjkl;'`#\\zxcvbnm,./#*# "

/* @pt A letra que keyboard.c entrega quando se aperta a tecla de apagar. */
/* @en The letter keyboard.c hands over when backspace is pressed. */
enum { APAGA = 8 };

/* @pt Estas são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These are yours: they came from the missions of act 11 of RatStudio. */
void entrada(Entrada *e, uint32_t rotina);
void relogio(unsigned batidas, char *out);
char tecla(int codigo, bool *shift);

#endif
