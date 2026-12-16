/* char, quoted texts and the functions over them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int vogais(const char *s)
{
    int n = 0;
    for (; *s != '\0'; s++) {
        switch (*s) {
        case 'a': case 'e': case 'i': case 'o': case 'u':
            n++;
            break;
        default:
            break;
        }
    }
    return n;
}

static void inverte(char *s)
{
    int i = 0;
    int j = strlen(s) - 1;
    while (i < j) {
        char t = s[i];
        s[i++] = s[j];
        s[j--] = t;
    }
}

int main(void)
{
    char nome[] = "ratazana";
    char grande[20] = "rato";
    char letras[3] = {'a', 'b', 'c'};
    const char *fixo = "queijo" " suico";
    printf("%s %d %d\n", nome, (int)sizeof nome, (int)strlen(nome));
    printf("[%10s][%-10s][%.3s][%5d][%05d][%-5d]\n", nome, "ab", nome, 42, 42, 42);
    printf("%c%c%c %x %d\n", letras[0], letras[1], letras[2], 255, 'A');
    inverte(nome);
    puts(nome);
    strcat(grande, " de rua");
    puts(grande);
    strcpy(grande, "outro");
    printf("%s %d\n", grande, vogais(grande));
    printf("%d %d %d\n", strcmp("abc", "abd") < 0, strcmp("b", "abc") > 0, strcmp("x", "x") == 0);
    printf("%d\n", strncmp("ratinho", "ratazana", 3) == 0);
    printf("%s\n", strchr(fixo, 's'));
    printf("%d %d %d\n", strchr(fixo, 'z') == NULL, atoi("  -37x"), abs(-9));
    char c = 127;
    c++;
    int grande_demais = (char)300;
    printf("%d %d\n", c, grande_demais);
    char *copia = malloc(strlen(fixo) + 1);
    strcpy(copia, fixo);
    copia[0] = 'Q';
    printf("%s %s\n", copia, fixo);
    free(copia);
    int zeros[4];
    memset(zeros, 0, sizeof zeros);
    memcpy(&zeros[1], &zeros[0], sizeof(int));
    printf("%d %c\n", zeros[3], "rato"[2]);
    putchar('!');
    putchar('\n');
    return c != -128;
}
