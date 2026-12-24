#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char tag; int count; unsigned char bits[]; } Bag;
typedef struct { char a; int b; short c; } Loose;
struct Nested { char c; Loose in; };

int main(void)
{
    unsigned char b = 200;
    uint8_t wrap = 255;
    signed char s = (signed char)b;
    wrap++;
    b >>= 1;
    printf("%d %d %d %d\n", b, wrap, s, (unsigned char)300);
    uint8_t flags = 0;
    flags |= 1u << 7;
    flags ^= 0x81;
    printf("%u %u\n", (unsigned)flags, (unsigned)(uint8_t)~flags);
    uint16_t half = 65535;
    uint32_t word = UINT32_MAX;
    half += 2;
    printf("%d %u %d\n", half, word, UINT8_MAX);

    Bag *bag = malloc(sizeof(Bag) + 10 * sizeof(unsigned char));
    if (bag == NULL) return 1;
    bag->count = 10;
    for (int i = 0; i < bag->count; i++) bag->bits[i] = (unsigned char)(i * 40);
    printf("%d %d %d %d\n", (int)sizeof(Bag), (int)offsetof(Bag, bits), bag->bits[6], bag->bits[7]);
    free(bag);
    printf("%d %d %d\n", (int)offsetof(Loose, b), (int)offsetof(Loose, c), (int)offsetof(struct Nested, in));

    float f = 1.0f;
    uint32_t raw;
    memcpy(&raw, &f, sizeof raw);
    const unsigned char *each = (const unsigned char *)&raw;
    size_t n = sizeof raw;
    printf("%x %d %d\n", raw, each[3], (int)n);
    unsigned char text[] = "rat";
    printf("%d %d\n", (int)sizeof text, text[0]);
    return 0;
}
