#include "shell.h"

#include "comandos.h"
#include "commands.h"
#include "console.h"
#include "messages.h"
#include "notes.h"

static char line[LETRAS];
static int length;
static bool splits;

void shell_start(void)
{
    char probe[] = "a b";
    char *words[2];
    splits = separa(probe, words, 2) == 2;
    if (splits) {
        say(SAY_COMMANDS, GREEN);
        say(SAY_PROMPT, GREEN);
    }
}

static void run(void)
{
    char *words[PALAVRAS];
    int n = separa(line, words, PALAVRAS);
    if (n > 0 && !executa(commands, commands_count, n, words)) {
        say(SAY_UNKNOWN, AMBER);
        say(words[0], AMBER);
        say("\n", AMBER);
    }
    say(SAY_PROMPT, GREEN);
}

static void enter(void)
{
    say("\n", WHITE);
    if (splits) {
        run();
    } else if (length > 0) {
        /* @pt Sem palavras não há comandos: a linha inteira vira uma nota. */
        /* @en With no words there are no commands: the whole line is a note. */
        notes_keep(line);
    }
    length = 0;
    line[0] = 0;
}

/* @pt edita diz quantas letras ficaram; a tela só acompanha. */
/* @en edita says how many letters are left; the screen only follows. */
void shell_type(char c)
{
    if (c == '\n') {
        enter();
        return;
    }
    const char letter[2] = {c, 0};
    int before = length;
    length = edita(line, length, LETRAS, c);
    if (length > before) {
        say(letter, WHITE);
    } else if (length < before) {
        console_erase();
    }
}
