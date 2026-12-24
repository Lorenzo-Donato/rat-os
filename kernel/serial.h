#ifndef SERIAL_H
#define SERIAL_H

/* @pt A porta serial COM1. O QEMU a mostra no terminal onde você o abriu. */
/* @en The serial port COM1. QEMU shows it in the terminal you started it from. */
void serial_start(void);
void serial_char(char c);
void serial_text(const char *s);

#endif
