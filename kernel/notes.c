#include "notes.h"

#include "console.h"
#include "memory.h"
#include "messages.h"

enum { KEPT = 4, LONGEST = 80 };

static char line[LONGEST];
static int length;
static char *kept[KEPT];
static int next;

/* @pt A mais antiga das quatro devolve o seu bloco antes de a nova pedir. */
/* @en The oldest of the four gives its block back before the new one asks. */
static void keep(void)
{
    memory_give(kept[next]);
    char *copy = memory_take(length + 1);
    kept[next] = copy;
    next = (next + 1) % KEPT;
    if (copy == 0) {
        say(SAY_NO_ROOM, AMBER);
        return;
    }
    for (int i = 0; i <= length; i++) {
        copy[i] = line[i];
    }
    say(SAY_KEPT, GREEN);
    say_number((uint32_t)copy, 16);
    say(SAY_LEFT, GREEN);
    say_number((uint32_t)memory_left(), 10);
    say("\n", GREEN);
}

void notes_type(char c)
{
    if (c != '\n') {
        if (length < LONGEST - 1) {
            line[length++] = c;
        }
        return;
    }
    line[length] = 0;
    if (length > 0 && memory_heap()) {
        keep();
    }
    length = 0;
}
