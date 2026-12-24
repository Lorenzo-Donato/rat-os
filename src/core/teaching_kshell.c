/* Slips and texts of act 11 on the shell. */
#include <stdio.h>

#include "core/kernel_shell.h"
#include "core/teaching_parts.h"

/* --- edita -------------------------------------------------------------------- */

OUTPUT(edita_stores) { kshell_edit(in, EDIT_STORES, out, size); }
OUTPUT(edita_no_end) { kshell_edit(in, EDIT_NO_END, out, size); }
OUTPUT(edita_too_far) { kshell_edit(in, EDIT_TOO_FAR, out, size); }

static const Slip edita_slips[] = {
    {edita_stores,
     {"O que APAGA faz com a linha?", "What does APAGA do to the line?"},
     {"A tecla de apagar entrou como letra. Trate APAGA antes: ela tira uma, em vez de pôr.",
      "The backspace went in as a letter. Deal with APAGA first: it takes one off, instead of adding."}},
    {edita_no_end,
     {"Quem lê a linha sabe onde ela acaba?", "Does whoever reads the line know where it ends?"},
     {"n diminuiu, mas o 0 continuou no lugar de antes, e a letra apagada ainda aparece. Grave linha[n] = 0 também ao apagar.",
      "n went down, but the 0 stayed where it was, and the erased letter still shows. Write linha[n] = 0 when erasing too."}},
    {edita_too_far,
     {"Onde cai o 0 quando a linha enche?", "Where does the 0 fall when the line is full?"},
     {"Com max letras, o 0 cai em linha[max], que já é do vizinho. Guarde um lugar para ele: só junte se n + 1 < max.",
      "With max letters, the 0 falls on linha[max], which is the neighbour's. Keep a place for it: only add if n + 1 < max."}},
};

static void edita_explain(const MissionInput *in, char *out, size_t size)
{
    int erased = 0;
    for (int i = 2; i < in->count; i++) {
        erased += in->v[i] == '\b';
    }
    snprintf(out, size, tell_english() ? "%d keys, %d of them APAGA (8). At most %d letters fit, and the 0."
                                       : "%d teclas, %d delas de APAGA (8). Cabem até %d letras, e o 0.",
             (int)in->v[1], erased, (int)in->v[0] - 1);
}

/* --- separa ------------------------------------------------------------------- */

OUTPUT(separa_whole) { kshell_split(in, SPLIT_WHOLE, out, size); }
OUTPUT(separa_no_end) { kshell_split(in, SPLIT_NO_END, out, size); }
OUTPUT(separa_spaces) { kshell_split(in, SPLIT_SPACES, out, size); }
OUTPUT(separa_no_max) { kshell_split(in, SPLIT_NO_MAX, out, size); }

static const Slip separa_slips[] = {
    {separa_whole,
     {"Onde a primeira palavra acaba?", "Where does the first word end?"},
     {"A linha inteira virou uma palavra. Ande até o espaço, ponha 0 nele e recomece dali.",
      "The whole line became one word. Walk to the space, put a 0 there and start again from it."}},
    {separa_no_end,
     {"Quem lê a primeira palavra para onde?", "Where does whoever reads the first word stop?"},
     {"Os endereços estão certos, mas nada marca o fim de cada palavra. Troque o espaço depois dela por 0.",
      "The addresses are right, but nothing marks the end of each word. Turn the space after it into a 0."}},
    {separa_spaces,
     {"Há uma palavra entre dois espaços seguidos?", "Is there a word between two spaces in a row?"},
     {"Cada espaço começou uma palavra, mesmo vazia. Pule todos os espaços antes de guardar um endereço.",
      "Each space started a word, even an empty one. Skip all the spaces before keeping an address."}},
    {separa_no_max,
     {"Quantos lugares palavras tem?", "How many places does palavras have?"},
     {"Você guardou mais de max palavras. No kernel, as que sobram caem em cima da memória do vizinho. Pare quando n == max.",
      "You kept more than max words. In the kernel, the extra ones fall over the neighbour's memory. Stop when n == max."}},
};

static void separa_explain(const MissionInput *in, char *out, size_t size)
{
    char line[MISSION_INPUTS] = "";
    for (int i = 2; i < in->count; i++) {
        line[i - 2] = (char)in->v[i];
        line[i - 1] = 0;
    }
    snprintf(out, size, tell_english() ? "The line is \"%s\", and at most %d words fit." : "A linha é \"%s\", e cabem até %d palavras.",
             line, (int)in->v[0]);
}

/* --- executa ------------------------------------------------------------------ */

OUTPUT(executa_never) { kshell_run(in, RUN_NEVER, out, size); }
OUTPUT(executa_prefix) { kshell_run(in, RUN_PREFIX, out, size); }
OUTPUT(executa_silent) { kshell_run(in, RUN_SILENT, out, size); }

static const Slip executa_slips[] = {
    {executa_never,
     {"Dois textos iguais moram no mesmo endereço?", "Do two equal texts live at the same address?"},
     {"== entre ponteiros compara endereços. O nome digitado é outra cópia: compare letra por letra, até o 0.",
      "== between pointers compares addresses. The name typed is another copy: compare letter by letter, up to the 0."}},
    {executa_prefix,
     {"ec e eco são o mesmo comando?", "Are ec and eco the same command?"},
     {"Você parou quando a palavra digitada acabou. Os dois textos precisam chegar ao 0 juntos.",
      "You stopped when the typed word ended. Both texts must get to the 0 together."}},
    {executa_silent,
     {"Quem chamou sabe que o comando rodou?", "Does the caller know that the command ran?"},
     {"O comando rodou, mas você devolveu false, e o shell vai dizer que não o conhece. Devolva true depois de chamar roda.",
      "The command ran, but you returned false, and the shell will say it does not know it. Return true after calling roda."}},
};

static void executa_explain(const MissionInput *in, char *out, size_t size)
{
    char right[80];
    kshell_run(in, RUN_RIGHT, right, sizeof right);
    bool found = right[0] != 'D';
    snprintf(out, size, tell_english() ? "%d commands in the table: ecos, eco, limpa, ajuda, in this order. The word typed %s."
                                       : "%d comandos na tabela: ecos, eco, limpa, ajuda, nesta ordem. A palavra digitada %s.",
             (int)in->v[0], tell_english() ? (found ? "is one of them" : "is none of them") : (found ? "é um deles" : "não é nenhum deles"));
}

const Teaching kshell_teachings[KSHELL_TEACHINGS] = {
    {"edita",
     {"O teclado entrega uma tecla por vez, e apagar também é uma tecla. Antes de haver um comando, alguém junta as letras numa linha e deixa corrigir. No terminal do seu computador é igual: o programa só vê a linha depois do Enter.",
      "The keyboard hands over one key at a time, and erasing is a key too. Before there is a command, someone puts the letters together in a line and lets you correct it. Your computer's terminal is the same: the program only sees the line after Enter."},
     {"n diz onde a próxima letra entra, e o 0 diz a quem lê onde parar. Mantendo os dois juntos, a linha é um texto válido depois de cada tecla.",
      "n says where the next letter goes, and the 0 tells the reader where to stop. Keeping both together, the line is a valid text after each key."},
     {"Trate outras teclas: uma que apague a palavra inteira, ou a linha. Só edita muda; a tela acompanha uma letra por vez, então shell.c também precisaria de um laço.",
      "Deal with other keys: one that erases the whole word, or the line. Only edita changes; the screen follows one letter at a time, so shell.c would need a loop too."},
     SLIPS(edita_slips), edita_explain, true},
    {"separa",
     {"É assim que argv nasce. O shell não copia as palavras: corta a linha com zeros e guarda onde cada uma começa. char **palavras é isso: um vetor de endereços de texto.",
      "This is how argv is born. The shell does not copy the words: it cuts the line with zeros and keeps where each one starts. That is what char **palavras is: an array of addresses of texts."},
     {"Uma passada só pela linha: pular espaços, guardar o começo, andar até o fim, cortar. Os espaços a mais somem sozinhos no primeiro passo.",
      "A single pass over the line: skip spaces, keep the start, walk to the end, cut. The extra spaces vanish on their own in the first step."},
     {"Aceite aspas: guarda \"dois  espacos\" poderia ser uma palavra com espaços dentro. É outro estado do mesmo laço.",
      "Accept quotes: keep \"two  spaces\" could be a word with spaces inside. It is another state of the same loop."},
     SLIPS(separa_slips), separa_explain, true},
    {"executa",
     {"Uma tabela liga nomes a funções. O shell não conhece os comandos: ele procura o nome e chama o que estiver ao lado. Comando novo é linha nova na tabela, e esta função não muda.",
      "A table ties names to functions. The shell does not know the commands: it looks for the name and calls what is beside it. A new command is a new line in the table, and this function does not change."},
     {"Comparar até o 0 dos dois textos separa eco de ecos, e quem chama fica sabendo, pelo bool, se deve reclamar.",
      "Comparing up to the 0 of both texts tells eco from ecos, and the caller learns, from the bool, whether to complain."},
     {"Digite kernel na mesa e converse com o seu. Depois abra commands.c, na pasta dele, e escreva um comando seu.",
      "Type kernel at the desk and talk to yours. Then open commands.c, in its folder, and write a command of your own."},
     SLIPS(executa_slips), executa_explain, true},
};
