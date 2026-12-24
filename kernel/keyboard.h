#ifndef KEYBOARD_H
#define KEYBOARD_H

void keyboard_start(void);

/* @pt A próxima letra digitada, ou 0 se não há nenhuma. */
/* @en The next letter typed, or 0 if there is none. */
char keyboard_read(void);

#endif
