/* @pt O fim, quando não dá para continuar. */
/* @en The end, when there is no way to go on. */
#include "panic.h"

#include "console.h"
#include "video.h"

_Noreturn void panic_at(const char *reason, const char *file, int line)
{
    panico(screen, reason, file, line);
    console_mirror();
    /* @pt cli desliga as interrupções: nada acorda o processador do hlt. */
    /* @en cli turns interrupts off: nothing wakes the processor from the hlt. */
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}
