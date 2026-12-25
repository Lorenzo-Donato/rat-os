/* @pt O RatKernel. Não há sistema operacional embaixo dele: nem printf, nem */
/* @pt malloc, nem para onde voltar. Tudo o que aparece na tela passa pelas */
/* @pt funções de video.h e aparelhos.h, suas, da RatStudio. */
/* @en The RatKernel. There is no operating system under it: no printf, no */
/* @en malloc, nowhere to return to. All that shows on the screen goes through */
/* @en the functions of video.h and aparelhos.h, yours, from RatStudio. */
#include <stdbool.h>
#include <stdint.h>

#include "aparelhos.h"
#include "clock.h"
#include "console.h"
#include "cpu.h"
#include "interrupts.h"
#include "keyboard.h"
#include "memory.h"
#include "messages.h"
#include "multiboot.h"
#include "paginacao.h"
#include "paging.h"
#include "panic.h"
#include "rats.h"
#include "serial.h"
#include "shell.h"
#include "tasks.h"
#include "video.h"

/* @pt Se word aparece em text. */
/* @en Whether word appears in text. */
static bool contains(const char *text, const char *word)
{
    for (; *text != 0; text++) {
        int i = 0;
        while (word[i] != 0 && text[i] == word[i]) {
            i++;
        }
        if (word[i] == 0) {
            return true;
        }
    }
    return false;
}

static void show_bits(int count)
{
    for (int i = 0; i < count; i++) {
        say("bit ", WHITE);
        say_number((uint32_t)i, 10);
        say(": 0x", WHITE);
        say_number(1u << i, 16);
        say(" = ", WHITE);
        say_number(1u << i, 10);
        say("\n", WHITE);
    }
}

/* @pt Com falta, o heap mora num lugar só dele e cresce sozinho. Antes disso, */
/* @pt é uma página qualquer. Sem a tabela de interrupções, uma falta de página */
/* @pt não teria quem a atendesse. */
/* @en With falta, the heap lives in a place of its own and grows by itself. */
/* @en Before that, it is a page like any other. With no interrupt table, a */
/* @en page fault would have no one to answer it. */
static void start_heap(bool listening)
{
    int pages = listening ? paging_start() : 0;
    if (pages > 0) {
        say(SAY_PAGING, WHITE);
        say_number((uint32_t)pages, 10);
        say("\n", WHITE);
    }
    if (paging_grows()) {
        memory_heap_start((void *)HEAP_INICIO, (int)(HEAP_FIM - HEAP_INICIO));
    } else {
        memory_heap_start(memory_page(), PAGINA);
    }
}

static void greet(const BootInfo *info, bool listening)
{
    say("\n  (\\_/)\n  (o.o)  ", GREEN);
    say(SAY_TITLE, WHITE);
    say("  (> <)  ", GREEN);
    say(SAY_OWNER, WHITE);
    say(SAY_SCREEN, WHITE);
    say_number((uint32_t)screen, 16);
    say("\n", WHITE);
    if ((info->flags & HAS_MEMORY) != 0) {
        say(SAY_MEMORY, WHITE);
        say_number(info->upper_kib, 10);
        say("\n", WHITE);
    }
    if ((info->flags & HAS_LOADER) != 0) {
        say(SAY_LOADER, WHITE);
        say(info->loader, AMBER);
        say("\n", WHITE);
    }
    say(SAY_PAGES, WHITE);
    say_number((uint32_t)memory_start(info), 10);
    say("\n", WHITE);
    start_heap(listening);
    say(listening ? SAY_TYPE : SAY_SLEEP, GREEN);
}

/* @pt No canto de cima, sem passar pelo cursor. */
/* @en In the top corner, without going through the cursor. */
static void show_clock(void)
{
    char text[9];
    relogio(clock_ticks(), text);
    uint32_t before = cpu_lock();
    int pos = escreve(screen, COLUNAS - 20, "            ", GREEN);
    escreve(screen, pos, text, GREEN);
    cpu_unlock(before);
}

/* @pt A vida do kernel: dorme, e só acorda quando um aparelho chama. */
/* @en The life of the kernel: it sleeps, and only wakes when a device calls. */
_Noreturn static void live(void)
{
    for (;;) {
        cpu_off();
        char letter = keyboard_read();
        if (letter == 0) {
            show_clock();
            cpu_wait();
        } else {
            cpu_on();
            shell_type(letter);
        }
    }
}

/* @pt Pedidos feitos em -append, para ver o kernel falhar. */
/* @en Requests made in -append, to see the kernel fail. */
static void obey(const char *command, bool listening)
{
    if (contains(command, "panic")) {
        PANIC(SAY_ASKED);
    }
    if (contains(command, "fault") && listening) {
        /* @pt Uma instrução que não existe. */
        /* @en An instruction that does not exist. */
        __asm__ volatile("ud2");
    }
}

void kernel_main(uint32_t magic, const BootInfo *info);

void kernel_main(uint32_t magic, const BootInfo *info)
{
    serial_start();
    console_clear();
    if (magic != MULTIBOOT) {
        PANIC(SAY_NO_LOADER);
    }
    const bool listening = interrupts_start();
    /* @pt Os 32 bits de um número não cabem em 25 linhas: sem rolar, só um byte. */
    /* @en The 32 bits of a number do not fit in 25 rows: with no scrolling, a byte. */
    show_bits(console_scrolls() ? 32 : 8);
    /* @pt O QEMU passa ao kernel o que você põe em -append. */
    /* @en QEMU hands the kernel what you put in -append. */
    if ((info->flags & HAS_COMMAND) != 0) {
        obey(info->command, listening);
    }
    greet(info, listening);
    console_mirror();
    if (listening) {
        clock_start();
        keyboard_start();
        tasks_start();
        rats_start();
        shell_start();
        live();
    }
}
