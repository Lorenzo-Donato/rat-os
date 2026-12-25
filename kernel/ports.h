#ifndef PORTS_H
#define PORTS_H

#include <stdint.h>

/* @pt O processador fala com os aparelhos por portas, com duas instruções que C */
/* @pt não tem. Por isso o assembly no meio do C. */
/* @en The processor talks to devices through ports, with two instructions that C */
/* @en does not have. Hence the assembly in the middle of the C. */

static inline void port_write(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t port_read(uint16_t port)
{
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

/* @pt Lê count números de 16 bits de uma vez, para a memória. */
/* @en Reads count 16-bit numbers at once, into memory. */
static inline void port_read_words(uint16_t port, void *to, uint32_t count)
{
    __asm__ volatile("rep insw" : "+D"(to), "+c"(count) : "d"(port) : "memory");
}

#endif
