#include "notes.h"

#include "console.h"
#include "memory.h"
#include "messages.h"

enum { KEPT = 4 };

static char *kept[KEPT];
static int next;

/* @pt A mais antiga das quatro devolve o seu bloco antes de a nova pedir. */
/* @en The oldest of the four gives its block back before the new one asks. */
void notes_keep(const char *text)
{
    if (!memory_heap()) {
        return;
    }
    int size = 1;
    while (text[size - 1] != 0) {
        size++;
    }
    memory_give(kept[next]);
    char *copy = memory_take(size);
    kept[next] = copy;
    next = (next + 1) % KEPT;
    if (copy == 0) {
        say(SAY_NO_ROOM, AMBER);
        return;
    }
    for (int i = 0; i < size; i++) {
        copy[i] = text[i];
    }
    say(SAY_KEPT, GREEN);
    say_number((uint32_t)copy, 16);
    say(SAY_LEFT, GREEN);
    say_number((uint32_t)memory_left(), 10);
    say("\n", GREEN);
}

void notes_show(void)
{
    for (int i = 0; i < KEPT; i++) {
        const char *note = kept[(next + i) % KEPT];
        if (note != 0) {
            say(note, WHITE);
            say("\n", WHITE);
        }
    }
}
