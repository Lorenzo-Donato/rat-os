/* @pt O fim, quando não dá para continuar. */
/* @en The end, when there is no way to go on. */
#include "panic.h"

#include "console.h"
#include "cpu.h"
#include "video.h"

_Noreturn void panic_at(const char *reason, const char *file, int line)
{
    /* @pt Com as interrupções desligadas, nada acorda o processador do hlt. */
    /* @en With interrupts off, nothing wakes the processor from the hlt. */
    cpu_off();
    panico(screen, reason, file, line);
    console_mirror();
    for (;;) {
        cpu_sleep();
    }
}
