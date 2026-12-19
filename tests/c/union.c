#include <stdio.h>

typedef union {
    int number;
    char name[7];
    _Static_assert(sizeof(int) == 4, "int");
} Item;

_Static_assert(sizeof(Item) == 8, "aligned storage");
_Static_assert(0xffffffffU > 42 && !0, "comparison");
union Label { char text[5]; char letter; };
struct Message { char flag; union Label label; };
_Static_assert(_Alignof(union Label) == 1, "byte alignment");
_Static_assert(sizeof(struct Message) == 6, "nested chars");
_Static_assert(_Alignof(Item) == _Alignof(int), "word alignment");
union Counter { unsigned value; char label[4]; };
struct Entry { int kind; Item item; };

int main(void)
{
    _Static_assert(sizeof(struct Entry) == 12, "nested");
    Item a = {.name = "rato"};
    Item b;
    b = a;
    printf("%s ", b.name);
    Item *p = &b;
    p->number = 21;
    union Counter counts[2] = {{7U}, {.value = 9U}};
    printf("%d %u\n", b.number, counts[0].value + counts[1].value);
    return 0;
}
