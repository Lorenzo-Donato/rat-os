/* Slips and texts of the missions on macros, void *, enums and variadic
 * functions. */
#include <stdio.h>

#include "core/teaching_parts.h"

/* --- quadrado ---------------------------------------------------------------- */

static void squares(int area, int parts, char *out, size_t size)
{
    snprintf(out, size, "Area: %d\nPartes: %d\n", area, parts);
}

OUTPUT(quadrado_bare)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    squares(a + b * a + b, 400 / b * b, out, size);
}
OUTPUT(quadrado_inside)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    squares((a + b) * (a + b), 400 / b * b, out, size);
}
OUTPUT(quadrado_outside)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    squares(a + b * a + b, 400 / (b * b), out, size);
}

static const Slip quadrado_slips[] = {
    {quadrado_bare,
     {"Troque x por a + b, à mão. Que conta aparece?",
      "Put a + b in the place of x, by hand. Which sum shows up?"},
     {"Aparece a + b * a + b, e a multiplicação vem primeiro. Feche cada x em parênteses, e a conta toda também.",
      "a + b * a + b shows up, and the multiplication goes first. Close each x in parentheses, and the whole sum too."}},
    {quadrado_inside,
     {"E quando há uma divisão antes da macro?",
      "What if there is a division before the macro?"},
     {"A área está certa. Mas 400 / (b) * (b) divide e depois multiplica. Falta um par de parênteses em volta de tudo.",
      "The area is right. But 400 / (b) * (b) divides and then multiplies. A pair of parentheses around it all is "
      "missing."}},
    {quadrado_outside,
     {"Quem protege o a + b lá dentro?",
      "Who protects the a + b in there?"},
     {"As partes estão certas. Falta fechar cada x: (x * x) com a + b ainda vira a + b * a + b.",
      "The parts are right. Each x still has to be closed: (x * x) with a + b still becomes a + b * a + b."}},
};

static void quadrado_explain(const MissionInput *in, char *out, size_t size)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    snprintf(out, size, tell_english() ? "(%d + %d) * (%d + %d) is %d. And 400 / (%d * %d) is %d." : "(%d + %d) * (%d + %d) dá %d. E 400 / (%d * %d) dá %d.",
             a, b, a, b, (a + b) * (a + b), b, b, 400 / (b * b));
}

/* --- generica ---------------------------------------------------------------- */

static void pairs(int a, int b, int c, int d, char *out, size_t size)
{
    snprintf(out, size, "%d %d\n%.1f %.1f\n", a, b, c / 2.0, d / 2.0);
}

OUTPUT(generica_ints) { pairs((int)in->v[1], (int)in->v[0], (int)in->v[2], (int)in->v[3], out, size); }
OUTPUT(generica_lost) { pairs((int)in->v[1], (int)in->v[1], (int)in->v[3], (int)in->v[3], out, size); }
OUTPUT(generica_same) { pairs((int)in->v[0], (int)in->v[1], (int)in->v[2], (int)in->v[3], out, size); }

static const Slip generica_slips[] = {
    {generica_ints,
     {"Um double tem quantos bytes?",
      "How many bytes does a double have?"},
     {"Os int trocaram; os double, de 8 bytes, só trocaram os 4 primeiros. Percorra os n bytes que a função recebeu.",
      "The ints were swapped; the doubles, of 8 bytes, only swapped the first 4. Walk through the n bytes the function "
      "was given."}},
    {generica_lost,
     {"Quem guarda o byte de a antes de ele ser apagado?",
      "Who keeps the byte of a before it is overwritten?"},
     {"Os dois ficaram com o valor de b. Guarde x[i] numa variável antes de gravar por cima.",
      "Both ended with the value of b. Keep x[i] in a variable before writing over it."}},
    {generica_same,
     {"Os bytes trocados voltaram ao lugar deles?",
      "Did the swapped bytes make it back into place?"},
     {"Nada mudou. Trocar as cópias dos endereços não basta: grave em x[i] e em y[i].",
      "Nothing changed. Swapping the copies of the addresses is not enough: write to x[i] and to y[i]."}},
};

static void generica_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, tell_english() ? "%d and %d swap their 4 bytes; %.1f and %.1f swap their 8." : "%d e %d trocam os seus 4 bytes; %.1f e %.1f trocam os seus 8.",
             (int)in->v[0], (int)in->v[1], in->v[2] / 2.0, in->v[3] / 2.0);
}

/* --- humor ------------------------------------------------------------------- */

typedef int (*Mood)(int mood, bool danger);

static void moods(const MissionInput *in, Mood next, char *out, size_t size)
{
    static const char *const names[] = {"calmo ", "alerta ", "fugindo "};
    int mood = 0;
    out[0] = 0;
    for (int i = 1; i < in->count; i++) {
        mood = next(mood, in->v[i] != 0);
        tell_text(out, size, names[mood]);
    }
}

static int calms_at_once(int mood, bool danger) { return !danger ? 0 : mood < 2 ? mood + 1 : 2; }
static int never_calms(int mood, bool danger) { return danger && mood < 2 ? mood + 1 : mood; }
static int runs_at_once(int mood, bool danger) { return danger ? 2 : mood > 0 ? mood - 1 : 0; }

OUTPUT(humor_drops) { moods(in, calms_at_once, out, size); }
OUTPUT(humor_stuck) { moods(in, never_calms, out, size); }
OUTPUT(humor_panics) { moods(in, runs_at_once, out, size); }

static const Slip humor_slips[] = {
    {humor_drops,
     {"De FUGINDO, um degrau para baixo é qual?",
      "From FUGINDO, which one is a step down?"},
     {"Quem fugia ficou calmo de uma vez. Sem perigo ele desce um degrau só: de FUGINDO para ALERTA.",
      "The rat that was fleeing became calm at once. Without danger it goes a single step down: from FUGINDO to ALERTA."}},
    {humor_stuck,
     {"O que muda quando o perigo passa?",
      "What changes when the danger is gone?"},
     {"O humor sobe e não desce. Falta a resposta de cada estado para perigo igual a 0.",
      "The mood goes up and never down. The answer of each state for danger equal to 0 is missing."}},
    {humor_panics,
     {"Um susto só já faz o rato fugir?",
      "Does a single scare make the rat run?"},
     {"Do CALMO ele passou direto a FUGINDO. O primeiro perigo o deixa em ALERTA; só o segundo o faz fugir.",
      "From CALMO it went straight to FUGINDO. The first danger leaves it in ALERTA; only the second makes it run."}},
};

static void humor_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s", tell_english() ? "Starting at calmo, with dangers " : "Começando em calmo, com perigos ");
    tell_values(out, size, in->v + 1, in->count - 1);
    tell_text(out, size, tell_english() ? ": each 1 goes one step up, each 0 goes one step down, and the ends hold." : ": cada 1 sobe um degrau, cada 0 desce um, e as pontas seguram.");
}

/* --- diario ------------------------------------------------------------------ */

OUTPUT(diario_first)
{
    snprintf(out, size, "queijo\nagua\n%d\nfim\n", (int)in->v[0]);
}
OUTPUT(diario_cut)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    snprintf(out, size, "queijo %d\nagua %d sala %d\n%d %d %d\nfim\n", a, b / 2, a, a, b, a + b);
}
OUTPUT(diario_skips_real)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    snprintf(out, size, "queijo %d\nagua sala %d\n%d %d %d\nfim\n", a, a, a, b, a + b);
}

static const Slip diario_slips[] = {
    {diario_first,
     {"Quantas letras o laço lê?",
      "How many letters does the loop read?"},
     {"Só o primeiro argumento de cada linha saiu. Repita até o 0 do texto tipos.",
      "Only the first argument of each line came out. Repeat until the 0 of the text tipos."}},
    {diario_cut,
     {"Que formato mostra a parte depois do ponto?",
      "Which format shows what comes after the point?"},
     {"O double perdeu a parte quebrada. Leia-o com va_arg(ap, double) e mostre-o com %.1f.",
      "The double lost its fraction. Read it with va_arg(ap, double) and print it with %.1f."}},
    {diario_skips_real,
     {"O argumento do f foi lido e mostrado?",
      "Was the argument of the f read and printed?"},
     {"O programa consome o double, mas não o mostra. Falta um printf com %.1f para a letra f.",
      "The program uses up the double, but does not print it. A printf with %.1f for the letter f is missing."}},
};

static void diario_explain(const MissionInput *in, char *out, size_t size)
{
    const int a = (int)in->v[0], b = (int)in->v[1];
    snprintf(out, size, tell_english() ? "\"sfsd\" takes a text, a double, a text and an int: agua %.1f sala %d." : "\"sfsd\" tira um texto, um double, um texto e um int: agua %.1f sala %d.", b / 2.0, a);
}

/* --- the texts --------------------------------------------------------------- */

const Teaching fluent_teachings[FLUENT_TEACHINGS] = {
    {"quadrado",
     {"#define troca texto antes de o compilador ver o programa. A macro não calcula nem conhece tipos: o que estiver "
      "escrito entre os parênteses entra no lugar de x, letra por letra, e só depois vira conta.",
      "#define swaps text before the compiler sees the program. A macro does not compute or know types: what is written "
      "between the parentheses takes the place of x, letter by letter, and only then becomes a sum."},
     {"Com ((x) * (x)), cada argumento chega fechado, e o resultado também. Nada em volta consegue entrar no meio da "
      "conta, seja um + dentro ou um / fora.",
      "With ((x) * (x)), each argument arrives closed, and so does the result. Nothing around it can get into the middle "
      "of the sum, be it a + inside or a / outside."},
     {"Uma função: static inline int quadrado(int x) { return x * x; } Ela calcula o argumento uma vez só, mesmo em "
      "quadrado(i++), e o compilador confere o tipo.",
      "A function: static inline int square(int x) { return x * x; } It works the argument out only once, even in "
      "square(i++), and the compiler checks the type."},
     SLIPS(quadrado_slips), quadrado_explain, false},
    {"generica",
     {"void * é um endereço sem tipo: aceita qualquer ponteiro, mas esqueceu o que há lá. Por isso a função recebe "
      "também o tamanho. E todo valor, no fundo, é uma fila de bytes, que unsigned char * sabe percorrer.",
      "void * is an address with no type: it takes any pointer, but forgot what is there. That is why the function also "
      "gets the size. And every value, deep down, is a row of bytes, which unsigned char * can walk."},
     {"Trocar todos os bytes é trocar o valor, seja ele qual for. A função não precisa saber o tipo: quem chama sabe, e "
      "conta com sizeof. qsort, da biblioteca do C, trabalha assim.",
      "Swapping every byte is swapping the value, whatever it is. The function need not know the type: the caller does, "
      "and tells it with sizeof. qsort, from the C library, works like this."},
     {"Com memcpy: um rascunho unsigned char t[16]; e três cópias de n bytes. Mais rápido, mas só serve enquanto n "
      "couber no rascunho.",
      "With memcpy: a scratch unsigned char t[16]; and three copies of n bytes. Faster, but it only works while n fits "
      "in the scratch."},
     SLIPS(generica_slips), generica_explain, false},
    {"humor",
     {"Um enum dá nome a números: CALMO é 0, ALERTA é 1. Com typedef, Humor vira um tipo, e a função diz o que recebe. "
      "Uma máquina de estados é isto: o estado de agora e o que aconteceu dizem o próximo.",
      "An enum gives numbers a name: CALMO is 0, ALERTA is 1. With typedef, Humor becomes a type, and the function says "
      "what it takes. A state machine is just this: the state now and what happened tell the next one."},
     {"Cada case responde por um humor só, e juntos cobrem todas as setas do desenho. Não há como chegar a um estado que "
      "ninguém escreveu.",
      "Each case answers for a single mood, and together they cover every arrow of the drawing. There is no way to reach "
      "a state nobody wrote."},
     {"Uma tabela: Humor t[3][2] = {{CALMO, ALERTA}, {CALMO, FUGINDO}, {ALERTA, FUGINDO}}; e return t[h][perigo]; as "
      "regras viram dados.",
      "A table: Humor t[3][2] = {{CALMO, ALERTA}, {CALMO, FUGINDO}, {ALERTA, FUGINDO}}; and return t[h][perigo]; the "
      "rules become data."},
     SLIPS(humor_slips), humor_explain, false},
    {"diario",
     {"... numa função aceita quantos argumentos vierem, como faz o printf. va_start abre a lista, va_arg tira o próximo "
      "e va_end fecha. Ninguém confere tipos nem quantidade: a função precisa que alguém lhe conte.",
      "... in a function takes as many arguments as come, as printf does. va_start opens the list, va_arg takes the next "
      "one and va_end closes it. Nobody checks types or how many: somebody has to tell the function."},
     {"O texto tipos conta à função o que foi passado, e a cada letra corresponde um va_arg do tipo certo. Se um fosse "
      "pulado, todos os seguintes sairiam trocados.",
      "The text tipos tells the function what was passed, and each letter has a va_arg of the right type. If one were "
      "skipped, all the next ones would come out wrong."},
     {"Um switch (tipos[i]) deixa cada letra no seu case e um default para as desconhecidas. E passar ap a vprintf "
      "reaproveita um formato pronto, no C de verdade.",
      "A switch (tipos[i]) gives each letter its case and a default for the unknown ones. And handing ap to vprintf "
      "reuses a ready format, in real C."},
     SLIPS(diario_slips), diario_explain, false},
};
