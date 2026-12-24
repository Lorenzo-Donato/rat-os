/* @pt Os comandos do shell. Para criar um seu, escreva a função e ponha uma */
/* @pt linha na tabela, no fim do arquivo. */
/* @en The commands of the shell. To make one of your own, write the function */
/* @en and add a line to the table, at the end of the file. */
#include "commands.h"

#include "console.h"
#include "memory.h"
#include "messages.h"
#include "notes.h"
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

static void stop(int n, char **words)
{
    (void)n;
    (void)words;
    PANIC(SAY_ORDERED);
}

const Comando commands[] = {
    {CMD_HELP, help},   {CMD_ECHO, echo}, {CMD_CLEAR, clear}, {CMD_MEMORY, memory},
    {CMD_KEEP, keep},   {CMD_NOTES, notes}, {CMD_PANIC, stop},
};
const int commands_count = sizeof commands / sizeof commands[0];
