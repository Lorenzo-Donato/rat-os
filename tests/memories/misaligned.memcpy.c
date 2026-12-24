#include <stdio.h>
#include <string.h>

int main(void)
{
    char mensagem[5];
    for (int i = 0; i < 5; i++) {
        mensagem[i] = ler();
    }
    int valor;
    memcpy(&valor, mensagem + 1, sizeof valor);
    printf("%d %d\n", mensagem[0], valor);
    return 0;
}
