/* @pt O console: a tela, um cursor e as suas funções. */
/* @en The console: the screen, a cursor and your functions. */
#include "console.h"

#include "cpu.h"
#include "serial.h"
#include "video.h"

uint16_t *const screen = (uint16_t *)0xB8000;
static int cursor;

void console_clear(void)
{
    for (int i = 0; i < COLUNAS * LINHAS; i++) {
        screen[i] = celula(' ', WHITE);
    }
    cursor = 0;
}

bool console_scrolls(void)
{
    console_clear();
    screen[COLUNAS] = celula('^', WHITE);
    rola(screen, WHITE);
    bool moved = (screen[0] & 0xFF) == '^';
    console_clear();
    return moved;
}

/* @pt escreve para no fim da tela. Por isso as letras vão uma a uma: antes */
/* @pt de cada uma ainda dá tempo de rolar. */
/* @en escreve stops at the end of the screen. So the letters go one by one: */
/* @en before each of them there is still time to scroll. */
void say(const char *s, int color)
{
    for (; *s != 0; s++) {
        const char letter[2] = {*s, 0};
        uint32_t before = cpu_lock();
        if (cursor >= COLUNAS * LINHAS) {
            rola(screen, WHITE);
            cursor -= COLUNAS;
        }
        cursor = escreve(screen, cursor, letter, color);
        cpu_unlock(before);
    }
}

void say_number(uint32_t n, int base)
{
    char digits[33];
    numero(n, base, digits);
    say(digits, AMBER);
}

void console_erase(void)
{
    uint32_t before = cpu_lock();
    if (cursor > 0) {
        cursor--;
        screen[cursor] = celula(' ', WHITE);
    }
    cpu_unlock(before);
}

/* @pt Lê a tela de volta e a manda pela serial, sem os espaços do fim. */
/* @en Reads the screen back and sends it over serial, without trailing blanks. */
void console_mirror(void)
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
