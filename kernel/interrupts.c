/* @pt As interrupções: quem chama e quem atende. Este arquivo não conhece */
/* @pt nenhum aparelho; cada um registra a sua função. */
/* @en Interrupts: who calls and who answers. This file knows no device; each */
/* @en one registers its own function. */
#include "interrupts.h"

#include "aparelhos.h"
#include "cpu.h"
#include "messages.h"
#include "panic.h"
#include "ports.h"
#include "video.h"

/* @pt O processador fica com os números 0 a 31; os aparelhos vêm depois. */
/* @en The processor keeps numbers 0 to 31; the devices come after. */
enum { EXCEPTIONS = 32, VECTORS = EXCEPTIONS + LINES, VECTOR_BYTES = 16, PAGE_FAULT = 14 };

/* @pt Os dois controladores de interrupção, de 8 linhas cada. */
/* @en The two interrupt controllers, with 8 lines each. */
enum { FIRST = 0x20, SECOND = 0xA0, SECOND_LINE = 2, DONE = 0x20 };

/* @pt O que vectors.S deixa na pilha. */
/* @en What vectors.S leaves on the stack. */
typedef struct {
    uint32_t registers[8];
    uint32_t vector;
    uint32_t error;
    uint32_t address;
} Interrupted;

extern const uint8_t vectors[];
const void *interrupt_handle(const Interrupted *at);

static Entrada table[VECTORS];
static void (*handlers[LINES])(void);
static const void *(*changer)(const void *stack);
static bool (*fixer)(uint32_t error);

/* @pt De fábrica, os aparelhos usam números que o processador também usa. */
/* @pt Esta conversa muda os deles para 32 em diante e cala todas as linhas. */
/* @en Out of the box, devices use numbers the processor also uses. This talk */
/* @en moves theirs to 32 and up and silences every line. */
static void move_lines(void)
{
    port_write(FIRST, 0x11);
    port_write(SECOND, 0x11);
    port_write(FIRST + 1, EXCEPTIONS);
    port_write(SECOND + 1, EXCEPTIONS + 8);
    port_write(FIRST + 1, 1 << SECOND_LINE);
    port_write(SECOND + 1, SECOND_LINE);
    port_write(FIRST + 1, 0x01);
    port_write(SECOND + 1, 0x01);
    port_write(FIRST + 1, 0xFF & ~(1 << SECOND_LINE));
    port_write(SECOND + 1, 0xFF);
}

bool interrupts_start(void)
{
    for (int i = 0; i < VECTORS; i++) {
        entrada(&table[i], (uint32_t)(vectors + i * VECTOR_BYTES));
    }
    if (table[0].tipo != INTERRUPCAO) {
        return false;
    }
    move_lines();
    cpu_table(table, sizeof table);
    return true;
}

void interrupts_on(int line, void (*handler)(void))
{
    uint16_t mask = line < 8 ? FIRST + 1 : SECOND + 1;
    handlers[line] = handler;
    port_write(mask, (uint8_t)(port_read(mask) & ~(1 << line % 8)));
}

void interrupts_change(const void *(*change)(const void *stack))
{
    changer = change;
}

void interrupts_fault(bool (*fix)(uint32_t error))
{
    fixer = fix;
}

static char *join(char *out, const char *s)
{
    while (*s != 0) {
        *out++ = *s++;
    }
    *out = 0;
    return out;
}

/* @pt O processador não conseguiu executar uma instrução: não há como seguir. */
/* @en The processor could not run an instruction: there is no way to go on. */
_Noreturn static void exception(const Interrupted *at)
{
    static char text[COLUNAS];
    char digits[33];
    char *end = join(text, SAY_EXCEPTION);
    numero(at->vector, 10, digits);
    end = join(end, digits);
    end = join(end, SAY_AT);
    numero(at->address, 16, digits);
    end = join(end, digits);
    if (at->vector == PAGE_FAULT) {
        end = join(end, SAY_TOUCHED);
        numero(cpu_touched(), 16, digits);
        join(end, digits);
    }
    PANIC(text);
}

const void *interrupt_handle(const Interrupted *at)
{
    if (at->vector == PAGE_FAULT && fixer != 0 && fixer(at->error)) {
        return at;
    }
    if (at->vector < EXCEPTIONS) {
        exception(at);
    }
    int line = (int)at->vector - EXCEPTIONS;
    if (handlers[line] != 0) {
        handlers[line]();
    }
    /* @pt Sem este aviso, o controlador não manda a próxima. */
    /* @en Without this notice, the controller does not send the next one. */
    if (line >= 8) {
        port_write(SECOND, DONE);
    }
    port_write(FIRST, DONE);
    return line == LINE_CLOCK && changer != 0 ? changer(at) : at;
}
