#ifndef RATOS_VM_PRINT_H
#define RATOS_VM_PRINT_H

/* Internal to the parser: the statements that write on the output. Each
 * becomes an S_PRINTF, with its arguments checked against the format. */

int parse_printf(void);
int parse_puts(void);
int parse_putchar(void);

#endif
