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
    __asm__ volatile("lidt %0" : : "m"(where) : "memory");
}

/* @pt Entrega o diretório ao processador e liga a paginação (bit 31 de CR0). O */
/* @pt bit 16 faz o próprio kernel respeitar as páginas só de leitura. */
/* @en Hands the directory to the processor and turns paging on (bit 31 of */
/* @en CR0). Bit 16 makes the kernel itself respect the read-only pages. */
static inline void cpu_paging(const uint32_t *directory)
{
    uint32_t control;
    __asm__ volatile("mov %1, %%cr3; mov %%cr0, %0; or $0x80010000, %0; mov %0, %%cr0"
                     : "=&r"(control) : "r"(directory) : "memory", "cc");
}

/* @pt O endereço que faltou, na última falta de página. */
/* @en The address that was missing, in the last page fault. */
static inline uint32_t cpu_touched(void)
{
    uint32_t address;
    __asm__ volatile("mov %%cr2, %0" : "=r"(address));
    return address;
}

/* @pt Lê um endereço qualquer, até o 0, que em C não se pode ler. */
/* @en Reads any address, even 0, which C may not read. */
static inline uint32_t cpu_peek(uint32_t address)
{
    uint32_t value;
    __asm__ volatile("movl (%1), %0" : "=r"(value) : "r"(address) : "memory");
    return value;
}

#endif
