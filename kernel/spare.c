/* @pt O lugar das peças que ainda não existem. Aqui está o mais simples que */
/* @pt deixa o kernel ligar; quando a sua chega, o ligador fica com ela. */
/* @en The place of the parts that do not exist yet. Here is the simplest that */
/* @en lets the kernel start; when yours arrives, the linker keeps that one. */
#include "aparelhos.h"
#include "comandos.h"
#include "disco.h"
#include "memoria.h"
#include "paginacao.h"
#include "tarefas.h"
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

WEAK int paginas(const Regiao *regioes, int n)
{
    (void)regioes;
    (void)n;
    return 0;
}

/* @pt Nenhuma página: o kernel fica sem heap. */
/* @en No page: the kernel is left without a heap. */
WEAK int quadro(uint8_t *mapa, int total)
{
    (void)mapa;
    (void)total;
    return -1;
}

WEAK void *kmalloc(Cabecalho *primeiro, char *fim, int bytes)
{
    (void)primeiro;
    (void)fim;
    (void)bytes;
    return 0;
}

/* @pt Nada volta: a memória livre só diminui. */
/* @en Nothing comes back: the free memory only shrinks. */
WEAK void kfree(Cabecalho *primeiro, char *fim, void *p)
{
    (void)primeiro;
    (void)fim;
    (void)p;
}

/* @pt Sem uma pilha pronta, não há tarefa nova. */
/* @en Without a stack made ready, there is no new task. */
WEAK uint32_t *prepara(uint32_t *topo, uint32_t rotina)
{
    (void)topo;
    (void)rotina;
    return 0;
}

/* @pt A vez nunca passa: só quem já rodava continua. */
/* @en The turn never passes: only the one already running goes on. */
WEAK int proxima(const Tarefa *tarefas, int n, int atual, unsigned agora)
{
    (void)tarefas;
    (void)n;
    (void)agora;
    return atual;
}

/* @pt Só junta: o que se digita errado fica. */
/* @en It only adds: what is typed wrong stays. */
WEAK int edita(char *linha, int n, int max, char c)
{
    if (c == APAGA || n + 1 >= max) {
        return n;
    }
    linha[n] = c;
    linha[n + 1] = 0;
    return n + 1;
}

/* @pt Nenhuma palavra: o kernel ainda não tem comandos. */
/* @en No word: the kernel has no commands yet. */
WEAK int separa(char *linha, char **palavras, int max)
{
    (void)linha;
    (void)palavras;
    (void)max;
    return 0;
}

/* @pt Não conhece comando nenhum. */
/* @en Knows no command at all. */
WEAK bool executa(const Comando *tabela, int total, int n, char **palavras)
{
    (void)tabela;
    (void)total;
    (void)n;
    (void)palavras;
    return false;
}

/* @pt Nada mapeado: a paginação fica desligada. */
/* @en Nothing mapped: paging stays off. */
WEAK bool mapeia(uint32_t *diretorio, uint32_t endereco, uint32_t fisico, int opcoes)
{
    (void)diretorio;
    (void)endereco;
    (void)fisico;
    (void)opcoes;
    return false;
}

WEAK uint32_t traduz(uint32_t *diretorio, uint32_t endereco)
{
    (void)diretorio;
    (void)endereco;
    return SEM_PAGINA;
}

/* @pt Toda falta de página é um erro: pânico. */
/* @en Every page fault is a mistake: panic. */
WEAK bool falta(uint32_t *diretorio, uint32_t endereco, int erro)
{
    (void)diretorio;
    (void)endereco;
    (void)erro;
    return false;
}

/* @pt Uma ordem vazia: o disco não é chamado. */
/* @en An empty order: the disk is not called. */
WEAK void pedido(Pedido *p, uint32_t setor, int quantos)
{
    (void)setor;
    (void)quantos;
    p->ordem = 0;
}

/* @pt Nada vai para a memória, e o carregador desiste. */
/* @en Nothing goes to memory, and the loader gives up. */
WEAK int carrega(const char *arquivo, const Segmento *segmentos, int n, char *memoria)
{
    (void)arquivo;
    (void)segmentos;
    (void)n;
    (void)memoria;
    return 0;
}
