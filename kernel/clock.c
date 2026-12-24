#include "clock.h"

#include "aparelhos.h"
#include "interrupts.h"
#include "ports.h"

/* @pt O cristal oscila tantas vezes por segundo; ele divide por um número nosso. */
/* @en The crystal swings this many times per second; it divides by our number. */
enum { CRYSTAL = 1193182, DIVISOR = CRYSTAL / BATIDAS, CHANNEL = 0x40, COMMAND = 0x43 };

/* @pt volatile: muda numa interrupção, fora do que o compilador enxerga. */
/* @en volatile: it changes in an interrupt, out of the compiler's sight. */
static volatile unsigned ticks;

static void tick(void)
{
    ticks++;
}

void clock_start(void)
{
    port_write(COMMAND, 0x34);
    port_write(CHANNEL, DIVISOR & 0xFF);
    port_write(CHANNEL, DIVISOR >> 8);
    interrupts_on(LINE_CLOCK, tick);
}

unsigned clock_ticks(void)
{
    return ticks;
}
