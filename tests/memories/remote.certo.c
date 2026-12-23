#include <stdio.h>

static int livres = 4;   // só a dona da página mexe
static int remotas = 0;  // devolvidos por outras threads
static int usados = 0;

int pede(void)
{
    if (livres == 0) {
        livres = remotas;
        remotas = 0;
    }
    if (livres == 0) {
        return 0;
    }
    livres--;
    usados++;
    return 1;
}

void devolve(int outra_thread)
{
    if (usados == 0) {
        return;
    }
    usados--;
    if (outra_thread) {
        remotas++;
    } else {
        livres++;
    }
}

int main(void)
{
    int n = ler();
    for (int i = 0; i < n; i++) {
        int x = ler();
        if (x == 0) {
            printf("%d ", pede());
        } else {
            devolve(x == 2);
        }
    }
    printf("\n");
    return 0;
}
