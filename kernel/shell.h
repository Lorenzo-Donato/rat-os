#ifndef SHELL_H
#define SHELL_H

/* @pt A conversa com quem digita: junta uma linha, e no Enter a entrega. */
/* @pt start mostra o convite, se separa já existe. */
/* @en The talk with who types: puts a line together, and hands it over on */
/* @en Enter. start shows the prompt, if separa is there yet. */
void shell_start(void);
void shell_type(char c);

#endif
