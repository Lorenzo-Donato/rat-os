#ifndef CPU_H
#define CPU_H

#include <stdint.h>

/* @pt Desliga as interrupções. */
/* @en Turns interrupts off. */
static inline void cpu_off(void)
{
    __asm__ volatile("cli" : : : "memory");
}

static inline void cpu_on(void)
{
    __asm__ volatile("sti" : : : "memory");
}

/* @pt Dorme até a próxima interrupção. sti só vale depois da instrução */
/* @pt seguinte, então nenhuma escapa entre as duas. */
/* @en Sleeps until the next interrupt. sti only counts after the next */
/* @en instruction, so none slips between the two. */
static inline void cpu_wait(void)
{
    __asm__ volatile("sti; hlt" : : : "memory");
}

static inline void cpu_sleep(void)
{
    __asm__ volatile("hlt");
}

/* @pt Desliga as interrupções e devolve como estavam, para cpu_unlock. */
/* @en Turns interrupts off and returns how they were, for cpu_unlock. */
static inline uint32_t cpu_lock(void)
{
    uint32_t before;
    __asm__ volatile("pushf; pop %0; cli" : "=r"(before) : : "memory");
    return before;
}

static inline void cpu_unlock(uint32_t before)
{
    __asm__ volatile("push %0; popf" : : "r"(before) : "memory", "cc");
}

/* @pt Conta ao processador onde está a tabela de interrupções. */
/* @en Tells the processor where the interrupt table is. */
static inline void cpu_table(const void *table, uint16_t bytes)
{
    struct __attribute__((packed)) {
        uint16_t last;
        uint32_t address;
    } where = {(uint16_t)(bytes - 1), (uint32_t)table};
    __asm__ volatile("lidt %0" : : "m"(where));
}

#endif
