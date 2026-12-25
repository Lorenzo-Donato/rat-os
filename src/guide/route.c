#include "guide/route.h"

#include <string.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "battle/conquest.h"
#include "core/catalog.h"
#include "guide/trail.h"
#include "memories/progress.h"
#include "progress/progress.h"
#include "story/story.h"

/* A step of the trail goes from one id to another; NULL is the end of the
 * trail. The others count from 0: chapters of the story and of Rat Memories,
 * groups of the API training, problems and sectors. */
typedef struct {
    RouteModule module;
    int stretch;
    const char *from, *to;
    int first, last;
    bool c_basics;
    const char *title[LANG_COUNT];
    const char *why[LANG_COUNT];
} Entry;

static const char *const stretches[][LANG_COUNT] = {
    {"PRIMEIROS PROGRAMAS", "FIRST PROGRAMS"},
    {"MEMÓRIA", "MEMORY"},
    {"ESTRUTURAS DE DADOS", "DATA STRUCTURES"},
    {"PADRÕES E COLÔNIAS", "PATTERNS AND COLONIES"},
    {"O FUNDO DA MÁQUINA", "THE BOTTOM OF THE MACHINE"},
};
enum { STRETCHES = sizeof stretches / sizeof stretches[0] };

static const Entry entries[] = {
    {ROUTE_TRAIL, 0, .from = "acordar", .to = "tipos", .c_basics = true,
     .title = {"Ato 1: variáveis e decisões", "Act 1: variables and decisions"},
     .why = {"Programas curtos, uma ideia de cada vez. Três campos da Arena entram no meio, para você ver o seu if mover um rato.",
             "Short programs, one idea at a time. Three fields of the Arena come in between, so that you see your if move a rat."}},
    {ROUTE_STORY, 0, .first = 0, .last = 0,
     .title = {"Capítulo 1: colher e entregar", "Chapter 1: gather and deliver"},
     .why = {"Junta o que você acabou de aprender: um if decide entre colher e voltar ao ninho.",
             "It joins what you just learned: an if chooses between gathering and going back to the nest."}},
    {ROUTE_TRAIL, 0, .from = "ronda", .to = "dentes", .c_basics = true,
     .title = {"Ato 2: laços", "Act 2: loops"},
     .why = {"Repetir é o que falta para o rato olhar em volta sem escrever a mesma linha quatro vezes.",
             "Repeating is what a rat needs to look around without the same line written four times."}},
    {ROUTE_TRAIL, 0, .from = "area", .to = "caminho", .c_basics = true,
     .title = {"Ato 3: funções", "Act 3: functions"},
     .why = {"Um bot é um conjunto de funções que o jogo chama. Aprenda a ler e a escrever as suas antes de enfrentar insetos e rivais.",
             "A bot is a set of functions the game calls. Learn to read and write them before you face bugs and rivals."}},
    {ROUTE_STORY, 0, .first = 1, .last = 1,
     .title = {"Capítulo 2: patrulha", "Chapter 2: patrol"},
     .why = {"Um laço olha os quatro lados do rato e acha os insetos, e uma função pronta anda até eles.",
             "A loop looks at the four sides of the rat and finds the bugs, and a ready function walks up to them."}},
    {ROUTE_DRILLS, 0, .first = DRILL_RAT, .last = DRILL_HANDS,
     .title = {"O rato, a vista e as mãos", "The rat, its eyes and its hands"},
     .why = {"As funções que todo bot usa, uma por exercício. Cada exercício decide um turno só.",
             "The functions every bot uses, one for each exercise. Each exercise decides a single turn."}},
    {ROUTE_STORY, 0, .first = 2, .last = 2,
     .title = {"Capítulo 3: a primeira batalha", "Chapter 3: the first battle"},
     .why = {"A primeira colônia rival. on_colony_turn() é mais uma função, e você já sabe escrever funções.",
             "The first rival colony. on_colony_turn() is one more function, and you already write functions."}},
    {ROUTE_TRAIL, 0, .from = "soma_v", .to = "rota", .c_basics = true,
     .title = {"Ato 4: vetores e matrizes", "Act 4: arrays and matrices"},
     .why = {"Muitos valores com um nome só. O mapa da Arena é uma matriz, e um caminho é um vetor de passos.",
             "Many values under one name. The Arena's map is a matrix, and a path is an array of steps."}},
    {ROUTE_STORY, 0, .first = 3, .last = 3,
     .title = {"Capítulo 4: o labirinto", "Chapter 4: the maze"},
     .why = {"A ordem em que o rato tenta as direções é um vetor, e a memória dele, casas numeradas.",
             "The order in which the rat tries directions is an array, and its memory, numbered cells."}},

    {ROUTE_TRAIL, 1, .from = "endereco", .to = "bilhete", .c_basics = true,
     .title = {"Ato 5: ponteiros", "Act 5: pointers"},
     .why = {"Vetores já são endereços em fila. Aqui você passa a escrever no lugar onde o dado mora.",
             "Arrays are already addresses in a row. Here you start to write in the place where the data lives."}},
    {ROUTE_MEMORIES, 1, .first = 0, .last = 2, .c_basics = true,
     .title = {"Capítulos 1 a 3: bytes e pilha", "Chapters 1 to 3: bytes and stack"},
     .why = {"Com ponteiros na mão, veja o que há dentro de um número e onde cada variável fica guardada.",
             "With pointers in hand, see what is inside a number and where each variable is kept."}},
    {ROUTE_TRAIL, 1, .from = "duplica", .to = "migalhas", .c_basics = true,
     .title = {"Ato 6: malloc e free", "Act 6: malloc and free"},
     .why = {"Pedir memória devolve um ponteiro: por isso o heap vem depois deles, e não antes.",
             "Asking for memory gives back a pointer: that is why the heap comes after them, and not before."}},
    {ROUTE_MEMORIES, 1, .first = 3, .last = 8,
     .title = {"Capítulos 4 a 9: a vida no heap", "Chapters 4 to 9: life on the heap"},
     .why = {"Você já usa malloc. Agora aprenda a achar vazamentos, ponteiros pendentes e estouros antes que eles achem você.",
             "You already use malloc. Now learn to find leaks, dangling pointers and overflows before they find you."}},

    {ROUTE_TRAIL, 2, .from = "desvio", .to = "visitadas",
     .title = {"Ato 7: structs, pilhas e filas", "Act 7: structs, stacks and queues"},
     .why = {"Structs juntam vetores e ponteiros num dado seu. A fila deste trecho é a que acha caminhos no mapa.",
             "Structs join arrays and pointers into data of your own. The queue in this part is the one that finds paths."}},
    {ROUTE_STORY, 2, .first = 4, .last = 6,
     .title = {"Capítulos 5 a 7: rotas e obras", "Chapters 5 to 7: routes and works"},
     .why = {"A busca em largura leva o rato pelo menor caminho, e ponteiros e structs entram na batalha.",
             "Breadth-first search takes the rat along the shortest path, and pointers and structs enter the battle."}},
    {ROUTE_TRAIL, 2, .from = "boot", .to = "achados",
     .title = {"Ato 7: tabelas, árvores e grafos", "Act 7: tables, trees and graphs"},
     .why = {"As mesmas peças de antes, ligadas de outro jeito: cada nó é uma struct com ponteiros para outras.",
             "The same pieces as before, joined another way: each node is a struct with pointers to others."}},
    {ROUTE_CATALOG, 2, .first = 0, .last = 19,
     .title = {"Os clássicos fáceis", "The easy classics"},
     .why = {"Problemas sem passo a passo. A pergunta agora é qual das estruturas que você conhece serve.",
             "Problems with no step by step. The question now is which of the structures you know fits."}},

    {ROUTE_TRAIL, 3, .from = "despacho", .to = "rodadas",
     .title = {"Ato 8: callbacks e padrões", "Act 8: callbacks and patterns"},
     .why = {"Seus bots já são grandes. Estados, planos e papéis são jeitos de mudá-los sem quebrar o resto.",
             "Your bots are big by now. States, plans and roles are ways to change them without breaking the rest."}},
    {ROUTE_STORY, 3, .first = 7, .last = 9,
     .title = {"Capítulos 8 a 10: até o Oráculo", "Chapters 8 to 10: up to the Oracle"},
     .why = {"Um papel para cada rato e rodadas que mudam o mapa: é onde os padrões do ato 8 fazem falta.",
             "A role for each rat and rounds that change the map: it is where the patterns of act 8 are missed."}},
    {ROUTE_TRAIL, 3, .from = "bolha", .to = "lotes",
     .title = {"Ato 9: ordenar e gastar menos", "Act 9: sorting and spending less"},
     .why = {"Nas batalhas, a oficina paga por boa ordenação, e quem gasta menos passos age primeiro.",
             "In battles, the workshop pays for good sorting, and whoever spends fewer steps acts first."}},
    {ROUTE_CATALOG, 3, .first = 20, .last = 39,
     .title = {"Os clássicos médios", "The medium classics"},
     .why = {"Programação dinâmica e casos traiçoeiros. A memoização do ato 9 é a chave de boa parte deles.",
             "Dynamic programming and tricky cases. The memoization of act 9 is the key to a good part of them."}},
    {ROUTE_CONQUEST, 3, .first = 0, .last = 0,
     .title = {"O primeiro setor da conquista", "The first sector of the conquest"},
     .why = {"O jogo inteiro, contra outra colônia e sem roteiro. Tudo o que veio antes serve aqui.",
             "The whole game, against another colony and with no script. All that came before is of use here."}},

    {ROUTE_MEMORIES, 4, .first = 9, .last = 15,
     .title = {"Capítulos 10 a 16: alocadores", "Chapters 10 to 16: allocators"},
     .why = {"Você sabe usar malloc e medir custo. Falta descobrir como um malloc é feito, e escrever o seu.",
             "You know how to use malloc and to measure cost. What is left is how a malloc is made, and writing yours."}},
    {ROUTE_TRAIL, 4, .from = "turno", .to = "cofre",
     .title = {"Ato 10: threads", "Act 10: threads"},
     .why = {"Duas linhas de execução na mesma memória. Só faz sentido para quem já sabe de quem é cada byte.",
             "Two threads in the same memory. It only makes sense to who knows whose each byte is."}},
    {ROUTE_TRAIL, 4, .from = "celula", .to = NULL,
     .title = {"Ato 11: RatKernel", "Act 11: RatKernel"},
     .why = {"Bits, ponteiros e textos, sem biblioteca nenhuma. Com as duas primeiras missões, digite kernel na mesa e inicie o seu no QEMU.",
             "Bits, pointers and texts, with no library at all. With the first two missions done, type kernel at the desk and boot yours in QEMU."}},
    {ROUTE_CATALOG, 4, .first = 40, .last = 49,
     .title = {"Os clássicos difíceis", "The hard classics"},
     .why = {"Duas ideias no mesmo problema: uma pilha que mede áreas, uma ordenação que conta, uma busca que volta atrás.",
             "Two ideas in the same problem: a stack that measures areas, a sort that counts, a search that turns back."}},
    {ROUTE_CONQUEST, 4, .first = 1, .last = 7,
     .title = {"Os outros setores da conquista", "The other sectors of the conquest"},
     .why = {"Cada setor traz mais que o anterior. Melhore o bot entre um e outro: é o jogo sem fim do RatOS.",
             "Each sector brings more than the one before. Improve the bot between them: it is RatOS's endless game."}},
};

int route_count(void)
{
    return (int)(sizeof entries / sizeof entries[0]);
}

/* --- what a step covers ---------------------------------------------------------- */

static int stage_of(const char *id)
{
    const int mission = mission_find(id);
    return mission >= 0 ? trail_of(STAGE_MISSION, mission) : trail_of(STAGE_FIELD, field_find(id));
}

static int drill_of(DrillGroup group, bool last)
{
    int found = 0;
    for (int i = 0; i < drill_count(); i++) {
        if (drill_at(i)->group == group) {
            found = i;
            if (!last) {
                break;
            }
        }
    }
    return found;
}

RouteStep route_at(int step)
{
    const Entry *e = &entries[step];
    RouteStep s = {.module = e->module, .first = e->first, .last = e->last, .stretch = e->stretch, .c_basics = e->c_basics};
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        s.title[lang] = e->title[lang];
        s.why[lang] = e->why[lang];
    }
    if (e->module == ROUTE_TRAIL) {
        s.first = stage_of(e->from);
        s.last = e->to != NULL ? stage_of(e->to) : trail_count() - 1;
    } else if (e->module == ROUTE_MEMORIES) {
        s.first = memories_first(e->first);
        s.last = memories_first(e->last) + memories_chapter(e->last)->count - 1;
    } else if (e->module == ROUTE_DRILLS) {
        s.first = drill_of((DrillGroup)e->first, false);
        s.last = drill_of((DrillGroup)e->last, true);
    }
    return s;
}

const char *route_title(int step)
{
    return entries[step].title[i18n_lang()];
}

const char *route_why(int step)
{
    return entries[step].why[i18n_lang()];
}

int route_stretch_count(void)
{
    return STRETCHES;
}

const char *route_stretch_name(int stretch)
{
    return stretches[stretch][i18n_lang()];
}

const char *route_module_name(RouteModule m)
{
    static const StrId names[ROUTE_MODULES] = {S_RT_TRAIL, S_RT_STORY, S_RT_MEMORIES, S_RT_DRILLS, S_RT_CATALOG, S_RT_CONQUEST};
    return tr(names[m]);
}

/* --- progress -------------------------------------------------------------------- */

static bool done(RouteModule m, int activity)
{
    switch (m) {
    case ROUTE_TRAIL: return trail_done(progress(), activity);
    case ROUTE_STORY: return story_is_cleared(story_progress(), activity);
    case ROUTE_MEMORIES: return memories_progress()->entry[activity].done;
    case ROUTE_DRILLS: return drill_solved(activity);
    case ROUTE_CATALOG: return catalog_progress()->entry[activity].solved;
    case ROUTE_CONQUEST: return activity < conquest()->held;
    default: return false;
    }
}

int route_size(int step)
{
    const RouteStep s = route_at(step);
    return s.last - s.first + 1;
}

int route_done(int step)
{
    const RouteStep s = route_at(step);
    int n = 0;
    for (int i = s.first; i <= s.last; i++) {
        n += done(s.module, i);
    }
    return n;
}

bool route_finished(int step)
{
    const RouteStep s = route_at(step);
    for (int i = s.first; i <= s.last; i++) {
        if (!done(s.module, i)) {
            return false;
        }
    }
    return true;
}

int route_activity(int step)
{
    const RouteStep s = route_at(step);
    for (int i = s.first; i <= s.last; i++) {
        if (!done(s.module, i)) {
            return i;
        }
    }
    return s.first;
}

const char *route_activity_title(int step, int activity)
{
    const Lang lang = i18n_lang();
    switch (entries[step].module) {
    case ROUTE_TRAIL: return trail_title(activity);
    case ROUTE_STORY: return story_at(activity)->title[lang];
    case ROUTE_MEMORIES: return memories_at(activity)->mission.title[lang];
    case ROUTE_DRILLS: return drill_at(activity)->words;
    case ROUTE_CATALOG: return catalog_at(activity)->mission.title[lang];
    case ROUTE_CONQUEST: return sector_at(activity)->name[lang];
    default: return "";
    }
}

int route_next(bool knows_c)
{
    for (int i = 0; i < route_count(); i++) {
        if (!(knows_c && entries[i].c_basics) && !route_finished(i)) {
            return i;
        }
    }
    return -1;
}
