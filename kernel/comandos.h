#ifndef COMANDOS_H
#define COMANDOS_H

#include "aparelhos.h"

/* @pt Quantas letras cabem numa linha, com o 0 do fim, e quantas palavras. */
/* @en How many letters fit in a line, with the final 0, and how many words. */
enum { LETRAS = 64, PALAVRAS = 8 };

/* @pt palavras[0] é o nome do comando, como em argv. */
/* @en palavras[0] is the name of the command, as in argv. */
typedef struct {
    const char *nome;
    void (*roda)(int n, char **palavras);
} Comando;

/* @pt Estas são suas: vieram das missões do ato 11 da RatStudio. */
/* @en These are yours: they came from the missions of act 11 of RatStudio. */
int edita(char *linha, int n, int max, char c);
int separa(char *linha, char **palavras, int max);
bool executa(const Comando *tabela, int total, int n, char **palavras);

#endif
