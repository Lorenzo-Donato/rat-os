#include "keyboard.h"

#include "aparelhos.h"
#include "interrupts.h"
#include "ports.h"

enum { DATA = 0x60, STATUS = 0x64, HAS_DATA = 1, ROOM = 32 };

/* @pt Uma fila circular entre a interrupção, que só mexe em written, e o */
/* @pt kernel, que só mexe em taken. Por isso ela não precisa de trava. */
/* @en A circular queue between the interrupt, which only moves written, and */
/* @en the kernel, which only moves taken. That is why it needs no lock. */
static volatile char queue[ROOM];
static volatile unsigned written;
static volatile unsigned taken;

static void key(void)
{
    static bool shift;
    char c = tecla(port_read(DATA), &shift);
    if (c != 0 && written - taken < ROOM) {
        queue[written % ROOM] = c;
        written++;
    }
}

void keyboard_start(void)
{
    /* @pt Uma tecla de antes do boot travaria a fila do aparelho. */
    /* @en A key from before the boot would hold the device's queue. */
    while ((port_read(STATUS) & HAS_DATA) != 0) {
        port_read(DATA);
    }
    interrupts_on(LINE_KEYBOARD, key);
}

char keyboard_read(void)
{
    if (taken == written) {
        return 0;
    }
    char c = queue[taken % ROOM];
    taken++;
    return c;
}
