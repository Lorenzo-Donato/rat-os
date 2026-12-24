#include "serial.h"

#include "ports.h"

enum { COM1 = 0x3F8, LINE_STATUS = COM1 + 5, ROOM_TO_SEND = 0x20 };

void serial_start(void)
{
    /* @pt Sem interrupções. */
    /* @en No interrupts. */
    port_write(COM1 + 1, 0x00);
    /* @pt Com o bit 7 aceso, as duas portas seguintes escolhem a velocidade: 115200. */
    /* @en With bit 7 lit, the next two ports choose the speed: 115200. */
    port_write(COM1 + 3, 0x80);
    port_write(COM1 + 0, 0x01);
    port_write(COM1 + 1, 0x00);
    /* @pt Apaga o bit 7 e pede 8 bits por caractere. */
    /* @en Puts out bit 7 and asks for 8 bits per character. */
    port_write(COM1 + 3, 0x03);
}

void serial_char(char c)
{
    while ((port_read(LINE_STATUS) & ROOM_TO_SEND) == 0) {
    }
    port_write(COM1, (uint8_t)c);
}

void serial_text(const char *s)
{
    while (*s != 0) {
        serial_char(*s++);
    }
}
