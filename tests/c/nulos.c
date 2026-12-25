#include <stdio.h>
#include <string.h>

/* A \0 inside a text: the bytes after it are there, and the functions that
 * read texts stop before them. */
static const char lista[] = "um\0dois\0";
static char curta[3] = "a\0b";

int main(void)
{
    char s[] = "a\0b";
    char t[8] = "x\0" "1\0";
    const char *p = "rato\0gato";
    printf("%d %d %d %c\n", (int)sizeof s, (int)strlen(s), s[1], s[2]);
    printf("%d %d %c %d %d\n", (int)sizeof t, (int)strlen(t), t[2], t[3], t[7]);
    printf("%s %s %d\n", p, p + 5, (int)sizeof("rato\0gato"));
    for (const char *q = lista; *q != 0; q += strlen(q) + 1) printf("[%s]", q);
    printf(" %d %d%d%d\n", (int)sizeof lista, curta[0], curta[1], curta[2]);

    /* one to three octal digits, as many as there are */
    char o[] = "\101\60\0601\18\7z";
    printf("%d:", (int)sizeof o);
    for (int i = 0; i < (int)sizeof o; i++) printf(" %d", o[i]);
    printf("\n%d %d %d %d\n", '\0', '\12' == '\n', '\101', '\377');
    printf("%d %d\n", "\377"[0], (unsigned char)"\200"[0]);

    /* texts that only differ after the \0 are different */
    const char *a = "igual\0x", *b = "igual\0y";
    printf("%d %c %c\n", strcmp(a, b), a[6], b[6]);
    char copy[8];
    memcpy(copy, a, sizeof("igual\0x"));
    printf("%s %c\n", copy, copy[6]);
    char rows[2][4] = {"a\0c", "\0de"};
    printf("%d %d %d %d\n", rows[0][2], rows[1][0], rows[1][1], (int)strlen(rows[1] + 1));
    puts("fim\0nunca");
    printf("antes\0depois %d");
    return s[2];
}
