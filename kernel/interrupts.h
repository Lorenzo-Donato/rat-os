#ifndef INTERRUPTS_H
#define INTERRUPTS_H

/* @pt As linhas por onde os aparelhos chamam o processador. */
/* @en The lines on which devices call the processor. */
enum { LINE_CLOCK = 0, LINE_KEYBOARD = 1, LINES = 16 };

/* @pt Monta a tabela. Daqui em diante, um erro do processador vira pânico. */
/* @en Builds the table. From here on, a processor error becomes a panic. */
void interrupts_start(void);

/* @pt Liga uma linha a quem a atende. */
/* @en Connects a line to what answers it. */
void interrupts_on(int line, void (*handler)(void));

#endif
