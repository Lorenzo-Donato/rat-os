#include <stdio.h>
#include <string.h>

#include "core/teaching_parts.h"

/* What R-07 knows about texts walked by hand and arrays of structs. */

/* --- recado ------------------------------------------------------------------- */

static int spaces(const MissionInput *in)
{
    int n = 0;
    for (int i = 1; i < in->count; i++) {
        n += in->v[i] == ' ';
    }
    return n;
}

/* What the starter does: each space is taken as the end of a word. */
OUTPUT(recado_spaces_and_one)
{
    snprintf(out, size, "Palavras: %d\n", spaces(in) + 1);
}

OUTPUT(recado_only_spaces)
{
    snprintf(out, size, "Palavras: %d\n", spaces(in));
}

OUTPUT(recado_letters)
{
    snprintf(out, size, "Palavras: %d\n", in->count - 1 - spaces(in));
}

static const Slip recado_slips[] = {
    {recado_spaces_and_one,
     {"Dois espaços seguidos separam quantas palavras?", "Two spaces in a row part how many words?"},
     {"O programa conta espaços e soma 1. Com espaços seguidos ou nas pontas, isso dá palavras que não existem.",
      "The program counts spaces and adds 1. With spaces in a row or at the ends, that makes words that do not exist."}},
    {recado_only_spaces,
     {"Quem conta a palavra depois do último espaço?", "Who counts the word after the last space?"},
     {"O total é o de espaços. Conte onde uma palavra começa, e não o que há entre elas.",
      "The total is the number of spaces. Count where a word starts, not what is between them."}},
    {recado_letters,
     {"Uma palavra de três letras vale quanto?", "How much is a word of three letters worth?"},
     {"O programa conta letras. Só a primeira de cada palavra deve contar: a que não tem outra letra antes.",
      "The program counts letters. Only the first of each word should count: the one with no letter before it."}},
};

static void recado_explain(const MissionInput *in, char *out, size_t size)
{
    char text[MISSION_INPUTS] = {0};
    int first = 0;
    for (int i = 1; i < in->count; i++) {
        text[i - 1] = (char)in->v[i];
        if (first == 0 && in->v[i] != ' ') {
            first = i;
        }
    }
    snprintf(out, size, tell_english() ? "The text is \"%s\", with %d spaces. " : "O texto é \"%s\", com %d espaços. ", text, spaces(in));
    if (first == 0) {
        tell_text(out, size, tell_english() ? "No word starts in it." : "Nenhuma palavra começa nele.");
    } else {
        tell_int(out, size, tell_english() ? "The first word starts in cell " : "A primeira palavra começa na casa ", first - 1);
        tell_text(out, size, ".");
    }
}

/* --- cracha ------------------------------------------------------------------- */

typedef struct {
    char name[MISSION_INPUTS];
    char place[MISSION_INPUTS];
} Badge;

static Badge badge_of(const MissionInput *in)
{
    Badge b = {{0}, {0}};
    const int n = in->v[0];
    for (int i = 0; i < n; i++) {
        b.name[i] = (char)in->v[1 + i];
    }
    for (int i = 0; i < in->v[1 + n]; i++) {
        b.place[i] = (char)in->v[2 + n + i];
    }
    return b;
}

/* What the starter does: with no 0, the reading goes on into the '#'. */
OUTPUT(cracha_no_end)
{
    const Badge b = badge_of(in);
    char text[24];
    memset(text, '#', 23);
    text[23] = 0;
    const size_t name = strlen(b.name);
    memcpy(text, b.name, name);
    text[name] = '@';
    memcpy(text + name + 1, b.place, strlen(b.place));
    snprintf(out, size, "[%s]\n", text);
}

OUTPUT(cracha_name_only)
{
    snprintf(out, size, "[%s]\n", badge_of(in).name);
}

OUTPUT(cracha_no_at)
{
    const Badge b = badge_of(in);
    snprintf(out, size, "[%s%s]\n", b.name, b.place);
}

static const Slip cracha_slips[] = {
    {cracha_no_end,
     {"De onde vêm os '#' depois do setor?", "Where do the '#' after the sector come from?"},
     {"Já estavam em para. Sem um 0 depois da última letra, quem imprime segue lendo o que havia ali.",
      "They were already in para. With no 0 after the last letter, printing goes on reading what was there."}},
    {cracha_name_only,
     {"O 0 do nome foi copiado também?", "Was the 0 of the name copied too?"},
     {"O texto acaba no primeiro 0. Se ele for copiado com o nome, o @ e o setor ficam depois do fim.",
      "The text ends at the first 0. If it is copied with the name, the @ and the sector come after the end."}},
    {cracha_no_at,
     {"O que separa o nome do setor?", "What parts the name from the sector?"},
     {"Falta para[k] = '@'; e k++; entre as duas cópias.", "para[k] = '@'; and k++; are missing between the two copies."}},
};

static void cracha_explain(const MissionInput *in, char *out, size_t size)
{
    const Badge b = badge_of(in);
    const int letters = (int)(strlen(b.name) + 1 + strlen(b.place));
    snprintf(out, size, tell_english() ? "%s@%s has %d letters: they fill para[0] to para[%d], and the 0 goes in para[%d]."
                                       : "%s@%s tem %d letras: elas ocupam para[0] até para[%d], e o 0 vai em para[%d].",
             b.name, b.place, letters, letters - 1, letters);
}

/* --- turma -------------------------------------------------------------------- */

/* Feeds rat `who`, or nobody if fed is false. */
static void turma_say(const MissionInput *in, int who, bool fed, char *out, size_t size)
{
    int32_t hunger[MISSION_INPUTS];
    char list[128];
    for (int i = 0; i < in->v[0]; i++) {
        hunger[i] = fed && i == who ? 0 : in->v[2 + 2 * i];
    }
    tell_spaced(hunger, in->v[0], list, sizeof list);
    snprintf(out, size, "Come: %d\n%s\n", (int)in->v[1 + 2 * who], list);
}

static int hungriest(const MissionInput *in, bool last)
{
    int who = 0;
    for (int i = 1; i < in->v[0]; i++) {
        const int32_t mine = in->v[2 + 2 * i];
        const int32_t best = in->v[2 + 2 * who];
        who = mine > best || (last && mine == best) ? i : who;
    }
    return who;
}

/* What the starter does: the address of a copy. */
OUTPUT(turma_copy)
{
    turma_say(in, hungriest(in, false), false, out, size);
}

OUTPUT(turma_last_tie)
{
    turma_say(in, hungriest(in, true), true, out, size);
}

OUTPUT(turma_first)
{
    turma_say(in, 0, true, out, size);
}

static const Slip turma_slips[] = {
    {turma_copy,
     {"Quem comeu: o rato da turma ou a cópia dele?", "Who ate: the rat in the class or its copy?"},
     {"A ficha certa foi escolhida, mas o endereço é o de uma cópia local. A fome em t não mudou.",
      "The right record was chosen, but the address is that of a local copy. The hunger in t did not change."}},
    {turma_last_tie,
     {"Dois com a mesma fome: quem está na frente?", "Two with the same hunger: who is ahead?"},
     {"Com >=, o de trás toma o lugar no empate. Use > para ficar com o primeiro.",
      "With >=, the one behind takes the place in a tie. Use > to keep the first."}},
    {turma_first,
     {"O endereço guardado muda durante o laço?", "Does the kept address change during the loop?"},
     {"A resposta é sempre t[0]. Quando achar mais fome, guarde &t[i].", "The answer is always t[0]. On finding more hunger, keep &t[i]."}},
};

static void turma_explain(const MissionInput *in, char *out, size_t size)
{
    const int who = hungriest(in, false);
    snprintf(out, size, tell_english() ? "The most hunger is %d, first seen in t[%d], rat %d. Its record in t must end with 0."
                                       : "A maior fome é %d, vista primeiro em t[%d], o rato %d. A ficha dele em t deve terminar com 0.",
             (int)in->v[2 + 2 * who], who, (int)in->v[1 + 2 * who]);
}

/* --- the texts ---------------------------------------------------------------- */

const Teaching record_teachings[RECORD_TEACHINGS] = {
    {"recado",
     {"Para percorrer um texto não é preciso saber o tamanho: o laço vai até a casa que vale 0, for (i = 0; s[i] != 0; i++). s[i] é uma letra, e se compara com aspas simples: ' '.",
      "To walk a text you need not know its size: the loop goes up to the cell that is 0, for (i = 0; s[i] != 0; i++). s[i] is one letter, compared with single quotes: ' '."},
     {"Invariante: antes de olhar s[i], total é o número de palavras que começaram antes de i. Cada palavra tem um só começo, com quantos espaços houver.",
      "Invariant: before looking at s[i], total is the number of words that started before i. Each word has one start only, however many spaces there are."},
     {"Lembrar se está dentro: int dentro = 0; um espaço põe 0; uma letra com dentro == 0 conta 1 e põe 1.",
      "Remember being inside: int inside = 0; a space sets 0; a letter with inside == 0 counts 1 and sets 1."},
     SLIPS(recado_slips), recado_explain, true},
    {"cracha",
     {"Juntar textos é copiar letra a letra para um vetor com lugar para todas e mais uma casa: a do 0 do fim. A variável k diz onde entra a próxima letra, e não volta a 0 no segundo texto.",
      "Joining texts is copying letter by letter to an array with room for all and one more cell: that of the final 0. The variable k says where the next letter goes, and does not return to 0 for the second text."},
     {"Invariante: para[0] até para[k - 1] já é o começo do crachá. No fim, para[k] = 0 separa o texto do que havia na memória.",
      "Invariant: para[0] to para[k - 1] is already the start of the badge. At the end, para[k] = 0 parts the text from what was in memory."},
     {"Com string.h: strcpy(para, nome); strcat(para, \"@\"); strcat(para, setor); Cada uma põe o 0 no fim.",
      "With string.h: strcpy(para, nome); strcat(para, \"@\"); strcat(para, setor); Each one puts the final 0."},
     SLIPS(cracha_slips), cracha_explain, true},
    {"turma",
     {"Num vetor de structs, t[i] é uma ficha e t[i].fome um campo dela. &t[i] é o endereço da ficha no vetor: quem recebe esse endereço muda a original. Já x = t[i] faz uma cópia.",
      "In an array of structs, t[i] is a record and t[i].fome one of its fields. &t[i] is the address of the record in the array: whoever gets it changes the original. But x = t[i] makes a copy."},
     {"A cópia local acaba quando a função retorna, e o endereço dela não serve mais. O vetor é de quem chamou e continua existindo.",
      "The local copy ends when the function returns, and its address is no longer good. The array belongs to the caller and goes on existing."},
     {"Guardar a posição em vez do endereço: int k = 0; no laço, k = i; no fim, return &t[k];",
      "Keep the position instead of the address: int k = 0; in the loop, k = i; at the end, return &t[k];"},
     SLIPS(turma_slips), turma_explain, true},
};
