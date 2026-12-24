/* @pt O lugar das peças que ainda não existem. Aqui está o mais simples que */
/* @pt deixa o kernel ligar; quando a sua chega, o ligador fica com ela. */
/* @en The place of the parts that do not exist yet. Here is the simplest that */
/* @en lets the kernel start; when yours arrives, the linker keeps that one. */
#include "aparelhos.h"
#include "video.h"

/* @pt weak: vale só se ninguém mais definir a função. */
/* @en weak: it only counts if no one else defines the function. */
#define WEAK __attribute__((weak))

WEAK void numero(unsigned n, int base, char *out)
{
    (void)n;
    (void)base;
    out[0] = '?';
    out[1] = 0;
}

/* @pt Nada sobe: o que vem depois cai por cima da última linha. */
/* @en Nothing moves up: what comes next falls over the last row. */
WEAK void rola(uint16_t *tela, int cor)
{
    (void)tela;
    (void)cor;
}

/* @pt Diz o motivo, no meio do que já estava lá, e não diz onde. */
/* @en Tells the reason, amid what was already there, and not where. */
WEAK void panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha)
{
    (void)arquivo;
    (void)linha;
    escreve(tela, 0, motivo, PANICO);
}

/* @pt Uma entrada vazia: ninguém atende, e as interrupções ficam desligadas. */
/* @en An empty entry: no one answers, and interrupts stay off. */
WEAK void entrada(Entrada *e, uint32_t rotina)
{
    (void)rotina;
    e->tipo = 0;
}

WEAK void relogio(unsigned batidas, char *out)
{
    (void)batidas;
    for (int i = 0; i < 8; i++) {
        out[i] = '?';
    }
    out[8] = 0;
}

/* @pt Sabe que houve uma tecla, mas não qual. */
/* @en Knows that there was a key, but not which. */
WEAK char tecla(int codigo, bool *shift)
{
    (void)shift;
    return (codigo & SOLTOU) != 0 ? 0 : '?';
}
