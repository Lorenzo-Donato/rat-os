#include <stdio.h>

typedef struct {
    int inicio;
    int tamanho;
    int livre;
} Bloco;

static Bloco blocos[8];
static int n;

void tira(int i) // o bloco i deixa de existir
{
    n--;
    for (int k = i; k < n; k++) {
        blocos[k] = blocos[k + 1];
    }
}

void devolve(int inicio)
{
    int i = 0;
    while (blocos[i].inicio != inicio) {
        i++;
    }
    blocos[i].livre = 1;
    if (i + 1 < n && blocos[i + 1].livre) {
        blocos[i].tamanho += blocos[i + 1].tamanho;
        tira(i + 1);
    }
    if (i > 0 && blocos[i - 1].livre) {
        blocos[i - 1].tamanho += blocos[i].tamanho;
        tira(i);
    }
}

int maior(void)
{
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (blocos[i].livre && blocos[i].tamanho > m) {
            m = blocos[i].tamanho;
        }
    }
    return m;
}

int main(void)
{
    int inicios[8];
    int fim = 0;
    n = ler();
    for (int i = 0; i < n; i++) {
        inicios[i] = fim;
        blocos[i].inicio = fim;
        blocos[i].tamanho = ler();
        blocos[i].livre = 0;
        fim += blocos[i].tamanho;
    }
    int voltas = ler();
    for (int i = 0; i < voltas; i++) {
        devolve(inicios[ler()]);
        printf("%d ", maior());
    }
    printf("\n");
    return 0;
}
