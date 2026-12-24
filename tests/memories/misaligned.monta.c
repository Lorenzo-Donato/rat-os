#include <stdio.h>
#include <string.h>

int main(void)
{
    char mensagem[5];
    for (int i = 0; i < 5; i++) {
        mensagem[i] = ler();
    }
    int valor = 0;
    for (int i = 4; i > 0; i--) {
        valor = valor * 256 + (mensagem[i] & 255);
    }
    printf("%d %d\n", mensagem[0], valor);
    return 0;
}
