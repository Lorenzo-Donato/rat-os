#include <stdio.h>
#include <stdbool.h>
#define HAS(flags, i) (((flags) & (1u << (i))) != 0)
_Static_assert(sizeof(_Bool) == 1, "byte");
static bool ready = 256;
struct Step { bool open; bool taken; };

bool allowed(bool value) { return value && ready; }

int main(void)
{
    unsigned flags = 5u;
    bool seen[4] = {false, 256, -2, true};
    struct Step cell = {.open = HAS(flags, 2), .taken = false};
    bool *p = seen;
    p[0] = allowed(cell.open && !cell.taken);
    p[3] = 0;
    bool present = p;
    printf("%d %d %d %d %d %d\n", ready, seen[0], seen[1], seen[2], seen[3], present);
    return 0;
}
