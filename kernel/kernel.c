/* @pt O RatKernel. Não há sistema operacional embaixo dele: nem printf, nem */
/* @pt malloc, nem para onde voltar. Tudo o que aparece na tela passa por */
/* @pt celula, escreve e numero, que você escreveu na RatStudio. */
/* @en The RatKernel. There is no operating system under it: no printf, no */
/* @en malloc, nowhere to return to. All that shows on the screen goes through */
/* @en celula, escreve and numero, which you wrote in RatStudio. */
#include "messages.h"
#include "serial.h"
#include "video.h"

enum { GREEN = 0x0A, WHITE = 0x0F, AMBER = 0x0E };
enum { MULTIBOOT = 0x2BADB002, HAS_MEMORY = 1 };

/* @pt O começo do que o Multiboot deixa na memória para o kernel. */
/* @en The beginning of what Multiboot leaves in memory for the kernel. */
typedef struct {
    uint32_t flags;
    uint32_t lower_kib;
    uint32_t upper_kib;
} BootInfo;

/* @pt O que se grava neste endereço aparece no monitor. */
/* @en What is written at this address shows on the monitor. */
static uint16_t *const screen = (uint16_t *)0xB8000;
static int cursor;

static void clear(void)
{
    for (int i = 0; i < COLUNAS * LINHAS; i++) {
        screen[i] = celula(' ', WHITE);
    }
    cursor = 0;
}

static void say(const char *s, int color)
{
    cursor = escreve(screen, cursor, s, color);
}

static void say_number(uint32_t n, int base)
{
    char digits[33];
    numero(n, base, digits);
    say(digits, AMBER);
}

/* @pt Lê a tela de volta e a manda pela serial, sem os espaços do fim. */
/* @en Reads the screen back and sends it over serial, without trailing blanks. */
static void mirror_screen(void)
{
    for (int y = 0; y < LINHAS; y++) {
        int end = COLUNAS;
        while (end > 0 && (screen[y * COLUNAS + end - 1] & 0xFF) == ' ') {
            end--;
        }
        for (int x = 0; x < end; x++) {
            serial_char((char)(screen[y * COLUNAS + x] & 0xFF));
        }
        serial_text("\r\n");
    }
    serial_text("[RatKernel]\r\n");
}

void kernel_main(uint32_t magic, const BootInfo *info);

void kernel_main(uint32_t magic, const BootInfo *info)
{
    serial_start();
    clear();
    say("  (\\_/)\n  (o.o)  ", GREEN);
    say(SAY_TITLE, WHITE);
    say("  (> <)  ", GREEN);
    say(SAY_OWNER, WHITE);
    say(SAY_SCREEN, WHITE);
    say_number((uint32_t)screen, 16);
    say("\n", WHITE);
    if (magic != MULTIBOOT) {
        say(SAY_NO_LOADER, AMBER);
    } else if ((info->flags & HAS_MEMORY) != 0) {
        say(SAY_MEMORY, WHITE);
        say_number(info->upper_kib, 10);
        say("\n", WHITE);
    }
    say(SAY_END, GREEN);
    mirror_screen();
}
