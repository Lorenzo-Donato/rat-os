/* @pt Os comandos do shell. Para criar um seu, escreva a função e ponha uma */
/* @pt linha na tabela, no fim do arquivo. */
/* @en The commands of the shell. To make one of your own, write the function */
/* @en and add a line to the table, at the end of the file. */
#include "commands.h"

#include "console.h"
#include "cpu.h"
#include "disco.h"
#include "disk.h"
#include "memory.h"
#include "messages.h"
#include "notes.h"
#include "paginacao.h"
#include "paging.h"
#include "panic.h"

static void help(int n, char **words)
{
    (void)n;
    (void)words;
    for (int i = 0; i < commands_count; i++) {
        say(commands[i].nome, WHITE);
        say(i + 1 < commands_count ? "  " : "\n", WHITE);
    }
}

static void echo(int n, char **words)
{
    for (int i = 1; i < n; i++) {
        say(words[i], WHITE);
        say(" ", WHITE);
    }
    say("\n", WHITE);
}

static void clear(int n, char **words)
{
    (void)n;
    (void)words;
    console_clear();
}

static void memory(int n, char **words)
{
    (void)n;
    (void)words;
    say(SAY_BYTES, WHITE);
    say_number((uint32_t)memory_left(), 10);
    say("\n", WHITE);
    say(SAY_USED, WHITE);
    say_number((uint32_t)memory_pages_used(), 10);
    say("\n", WHITE);
}

/* @pt Pede 100 KiB, grava em todos e devolve. O heap só tinha uma página. */
/* @en Asks for 100 KiB, writes to them all and gives back. The heap only had a */
/* @en page. */
static void fill(int n, char **words)
{
    enum { BYTES = 100 * 1024 };
    volatile char *block = memory_take(BYTES);
    if (block == 0) {
        say(SAY_NO_ROOM, AMBER);
        return;
    }
    memory(n, words);
    for (int i = 0; i < BYTES; i++) {
        block[i] = 1;
    }
    memory(n, words);
    memory_give((void *)block);
}

/* @pt As duas caixas de A a F servem; o que não é algarismo acaba o número. */
/* @en Both cases of A to F will do; what is not a digit ends the number. */
static uint32_t read_hex(const char *text)
{
    uint32_t value = 0;
    for (;; text++) {
        char c = *text >= 'a' ? (char)(*text - 'a' + 'A') : *text;
        if (c >= '0' && c <= '9') {
            value = value * 16 + (uint32_t)(c - '0');
        } else if (c >= 'A' && c <= 'F') {
            value = value * 16 + (uint32_t)(c - 'A' + 10);
        } else {
            return value;
        }
    }
}

static void physical(int n, char **words)
{
    uint32_t found = paging_physical(n > 1 ? read_hex(words[1]) : 0);
    if (found == SEM_PAGINA) {
        say(SAY_NO_PAGE, AMBER);
        return;
    }
    say("0x", WHITE);
    say_number(found, 16);
    say("\n", WHITE);
}

/* @pt Lê o endereço 0. Só a paginação percebe que isso é um erro. */
/* @en Reads address 0. Only paging notices that this is a mistake. */
static void null(int n, char **words)
{
    (void)n;
    (void)words;
    say(SAY_AT_ZERO, WHITE);
    say_number(cpu_peek(0), 16);
    say("\n", WHITE);
}

/* @pt separa pôs um 0 depois de cada palavra. Aqui elas voltam a ser um texto. */
/* @en separa put a 0 after each word. Here they become one text again. */
static void keep(int n, char **words)
{
    char text[LETRAS];
    int length = 0;
    for (int i = 1; i < n; i++) {
        if (i > 1) {
            text[length++] = ' ';
        }
        for (const char *c = words[i]; *c != 0; c++) {
            text[length++] = *c;
        }
    }
    text[length] = 0;
    if (length > 0) {
        notes_keep(text);
    }
}

static void notes(int n, char **words)
{
    (void)n;
    (void)words;
    notes_show();
}

/* @pt Uma linha: 16 bytes em hexadecimal e, no fim, como letras. */
/* @en A line: 16 bytes in hexadecimal and, at the end, as letters. */
static void dump_row(const uint8_t *bytes)
{
    char letters[17];
    for (int i = 0; i < 16; i++) {
        say(bytes[i] < 16 ? "0" : "", AMBER);
        say_number(bytes[i], 16);
        say(" ", WHITE);
        letters[i] = bytes[i] >= ' ' && bytes[i] <= '~' ? (char)bytes[i] : '.';
    }
    letters[16] = 0;
    say(letters, WHITE);
    say("\n", WHITE);
}

/* @pt O começo e o fim de um setor. O setor 0 acaba em 55 AA. */
/* @en The beginning and the end of a sector. Sector 0 ends in 55 AA. */
static void disk(int n, char **words)
{
    static uint8_t sector[SETOR];
    if (!disk_read(n > 1 ? read_hex(words[1]) : 0, 1, sector)) {
        say(SAY_NO_DISK, AMBER);
        say("\n", AMBER);
        return;
    }
    for (int at = 0; at < 64; at += 16) {
        dump_row(sector + at);
    }
    say("...\n", WHITE);
    dump_row(sector + SETOR - 16);
}

static void stop(int n, char **words)
{
    (void)n;
    (void)words;
    PANIC(SAY_ORDERED);
}

const Comando commands[] = {
    {CMD_HELP, help},   {CMD_ECHO, echo}, {CMD_CLEAR, clear}, {CMD_MEMORY, memory},
    {CMD_KEEP, keep},   {CMD_NOTES, notes}, {CMD_PANIC, stop},
    {CMD_FILL, fill},   {CMD_PHYSICAL, physical}, {CMD_NULL, null}, {CMD_DISK, disk},
};
const int commands_count = sizeof commands / sizeof commands[0];
