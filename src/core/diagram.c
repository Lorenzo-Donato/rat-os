#include "core/diagram.h"

#include <string.h>

#include "core/diagram_pen.h"

/* --- Diagram metadata --------------------------------------------------------- */

typedef struct {
    int frames;
    const char *title[LANG_COUNT];
    const char *captions[3][LANG_COUNT];
} DiagramMeta;

static const DiagramMeta metas[DIAG_COUNT] = {
    [DIAG_TYPES] = {
        .frames = 3,
        .title = {"Lousa: Tipos Primitivos & Bytes", "Whiteboard: Primitive Types & Bytes"},
        .captions = {
            {"1/3 Tamanhos na RatVM: char=1B, short=2B, int=4B, double=8B (sizeof diz o real!)",
             "1/3 RatVM sizes: char=1B, short=2B, int=4B, double=8B (sizeof reports exact size!)"},
            {"2/3 Divisão inteira (7/2=3) descarta o resto; (double)7/2 preserva 3.5!",
             "2/3 Integer division (7/2=3) drops remainder; (double)7/2 keeps 3.5!"},
            {"3/3 Todo char é um número ASCII ('A'=65, 'a'=97); unsigned só guarda >= 0.",
             "3/3 Every char is an ASCII number ('A'=65, 'a'=97); unsigned stores only >= 0."},
        },
    },
    [DIAG_ARRAYS] = {
        .frames = 3,
        .title = {"Lousa: Vetores 1D Contíguos na Memória", "Whiteboard: 1D Contiguous Arrays"},
        .captions = {
            {"1/3 int v[4] ocupa 4 casas vizinhas (+4 bytes cada): 0x1000, 0x1004, 0x1008, 0x100C.",
             "1/3 int v[4] sits in 4 neighbor slots (+4 bytes each): 0x1000..0x100C."},
            {"2/3 Índice começa no 0! v[2] salta 2x4 bytes a partir de v: exatamente *(v + 2).",
             "2/3 Indexing starts at 0! v[2] jumps 2x4 bytes from v: identical to *(v + 2)."},
            {"3/3 v[4] cai FORA do vetor! A RatVM barra na hora (no GCC vira bug silencioso!).",
             "3/3 v[4] steps OUT OF BOUNDS! RatVM halts immediately (GCC causes silent UB!)."},
        },
    },
    [DIAG_MATRIX] = {
        .frames = 3,
        .title = {"Lousa: Matrizes 2D & Vizinhos (DX/DY)", "Whiteboard: 2D Matrices & Neighbors"},
        .captions = {
            {"1/3 Matriz m[y][x]: 1º índice = LINHA (y, para baixo), 2º = COLUNA (x, direita).",
             "1/3 Matrix m[y][x]: 1st index = ROW (y, downward), 2nd = COLUMN (x, right)."},
            {"2/3 Na RAM (e no heap!), a grade vira uma fila reta: índice = y * largura + x.",
             "2/3 In RAM (and on the heap!), a 2D grid flattens row-by-row: index = y * width + x."},
            {"3/3 Vizinhos ortogonais com DX/DY: N(y-1,x) L(y,x+1) S(y+1,x) O(y,x-1) — base da BFS!",
             "3/3 4-way neighbors via DX/DY: N(y-1,x) E(y,x+1) S(y+1,x) W(y,x-1) — BFS foundation!"},
        },
    },
    [DIAG_POINTERS] = {
        .frames = 3,
        .title = {"Lousa: Ponteiros (& Endereço · * Conteúdo)", "Whiteboard: Pointers (& Addr · * Value)"},
        .captions = {
            {"1/3 int x = 10 cria uma caixa no endereço 0x1000 guardando o número 10.",
             "1/3 int x = 10 creates a box at address 0x1000 holding the number 10."},
            {"2/3 int *p = &x guarda o ENDEREÇO 0x1000 — agora p aponta direto para x!",
             "2/3 int *p = &x stores ADDRESS 0x1000 — now p points straight at x!"},
            {"3/3 *p = 25 segue a seta e altera x lá em 0x1000! É assim que troca(&a,&b) funciona.",
             "3/3 *p = 25 follows the arrow and updates x at 0x1000! That is how swap(&a,&b) works."},
        },
    },
    [DIAG_MEMORY_MAP] = {
        .frames = 3,
        .title = {"Lousa: Mapa da Memória (Pilha vs Heap)", "Whiteboard: Memory Map (Stack vs Heap)"},
        .captions = {
            {"1/3 4 zonas reais: 0x1000 Pilha (locais), 0x6000 Globais, 0x8000 Heap, 0x10000 Textos.",
             "1/3 4 real zones: 0x1000 Stack (locals), 0x6000 Globals, 0x8000 Heap, 0x10000 Strings."},
            {"2/3 Variáveis locais morrem no return; malloc() cria um bloco vivo no Heap (0x8000).",
             "2/3 Local variables vanish on return; malloc() carves a live block on the Heap (0x8000)."},
            {"3/3 O ponteiro retornado acha o bloco após o return — até você liberar com free(p)!",
             "3/3 The returned pointer still reaches the block after return — until free(p)!"},
        },
    },
    [DIAG_DYNAMIC] = {
        .frames = 3,
        .title = {"Lousa: malloc vs calloc vs free", "Whiteboard: malloc vs calloc vs free"},
        .captions = {
            {"1/3 Quando n só chega rodando (ler()), malloc(n * sizeof(int)) pede o tamanho exato!",
             "1/3 When n arrives at runtime (ler()), malloc(n * sizeof(int)) sizes exact memory!"},
            {"2/3 malloc deixa lixo (?) até você gravar; calloc(n, sizeof(int)) já entrega tudo 0!",
             "2/3 malloc leaves raw cells (?) until written; calloc(n, sizeof(int)) zeroes all bytes!"},
            {"3/3 Todo malloc/calloc exige free(p) ao terminar — esquecer gera vazamento (leak)!",
             "3/3 Every malloc/calloc needs free(p) when done — forgetting causes a memory leak!"},
        },
    },
    [DIAG_BFS] = {
        .frames = 3,
        .title = {"Lousa: BFS (Ondas + Fila FIFO + Visitados)", "Whiteboard: BFS (Ripples + FIFO Queue)"},
        .captions = {
            {"1/3 Início (0,0): coloque na fila qx/qy e marque dist[0][0] = 0.",
             "1/3 Start (0,0): enqueue into qx/qy and mark dist[0][0] = 0."},
            {"2/3 Retire da frente da fila, visite vizinhos livres (dist=1) e pule paredes (#).",
             "2/3 Pop from queue front, visit open neighbors (dist=1) and skip walls (#)."},
            {"3/3 Ondas 1 -> 2 -> 3 expandem por camadas: 1ª vez que tocar ♦ = MENOR caminho!",
             "3/3 Waves 1 -> 2 -> 3 expand layer by layer: 1st touch of ♦ = SHORTEST path!"},
        },
    },
    [DIAG_RATVM_VS_GCC] = {
        .frames = 2,
        .title = {"Honestidade: RatVM vs Compilador C (GCC/Clang)", "Honesty: RatVM vs Native C (GCC/Clang)"},
        .captions = {
            {"1/2 RatVM é um interpretador didático de C17: seguro, determinístico e com F7 passo a passo.",
             "1/2 RatVM is a teaching C17 interpreter: safe, deterministic, with F7 step debugging."},
            {"2/2 Não é 1:1 com GCC (sem SO, limites fixos), mas seu C transfere direto!",
             "2/2 Not 1:1 with GCC (no OS, strict bounds), yet your C transfers directly!"},
        },
    },
    [DIAG_TRADEOFFS] = {
        .frames = 2,
        .title = {"Trade-offs: Não Existe Uma Única Resposta!", "Trade-offs: No Single 'Right' Answer!"},
        .captions = {
            {"1/2 Toda solução equilibra 3 forças: Clareza <-> Passos (CPU) <-> Memória (Pilha/Heap).",
             "1/2 Every solution balances 3 forces: Clarity <-> Steps (CPU) <-> Memory (Stack/Heap)."},
            {"2/2 Laço vs recursão, guloso vs BFS, Eco vs Força: escolha o trade-off pro seu objetivo!",
             "2/2 Loop vs recursion, greedy vs BFS, Eco vs Force: pick the trade-off for your goal!"},
        },
    },
    [DIAG_FUNCTIONS] = {
        .frames = 3,
        .title = {"Lousa: Funções, main e return", "Whiteboard: Functions, main and return"},
        .captions = {
            {"1/3 O sistema chama a main; a main chama area. Os valores vão, e o return traz um de volta.",
             "1/3 The system calls main; main calls area. Values go in, and return brings one back."},
            {"2/3 return 0 na main quer dizer: deu certo. Outro número diz que houve um erro.",
             "2/3 return 0 in main means: it went well. Another number says there was an error."},
            {"3/3 Uma local nasce e morre em cada chamada; uma static nasce uma vez e se lembra.",
             "3/3 A local is born and dies on each call; a static is born once and remembers."},
        },
    },
    [DIAG_PATTERNS] = {
        .frames = 2,
        .title = {"Lousa: Desenhar com Laços", "Whiteboard: Drawing with Loops"},
        .captions = {
            {"1/2 O laço de fora conta as linhas; o de dentro repete o caractere; o \\n fecha a linha.",
             "1/2 The outer loop counts the lines; the inner one repeats the character; \\n ends the line."},
            {"2/2 Primeiro a tabela, depois a fórmula: n - 1 - i espaços e 2 * i + 1 asteriscos.",
             "2/2 First the table, then the formula: n - 1 - i spaces and 2 * i + 1 stars."},
        },
    },
    [DIAG_THREADS] = {
        .frames = 3,
        .title = {"Lousa: Threads, join e mutex", "Whiteboard: Threads, join and mutex"},
        .captions = {
            {"1/3 thrd_create põe outra função para andar ao lado; thrd_join espera ela acabar.",
             "1/3 thrd_create sets another function running beside; thrd_join waits for it to end."},
            {"2/3 Corrida de dados: as duas leem 5, as duas gravam 6, e uma das somas se perde.",
             "2/3 Data race: both read 5, both write 6, and one of the sums is lost."},
            {"3/3 O mutex é uma porta com uma chave só: ler, somar e gravar, uma thread de cada vez.",
             "3/3 A mutex is a door with a single key: read, add and write, one thread at a time."},
        },
    },
    [DIAG_BITS] = {
        .frames = 3,
        .title = {"Lousa: Bits, flags e campos", "Whiteboard: Bits, flags and fields"},
        .captions = {
            {"1/3 Um número é uma fila de bits. 1 << k é a casa k acesa, sozinha: uma máscara.",
             "1/3 A number is a row of bits. 1 << k is place k lit, alone: a mask."},
            {"2/3 Os quatro gestos das flags. Os bits fora da máscara ficam como estavam.",
             "2/3 The four gestures of flags. The bits outside the mask stay as they were."},
            {"3/3 Vários campos num número só: >> encosta o campo na casa 0, & corta o resto.",
             "3/3 Several fields in one number: >> brings the field to place 0, & cuts the rest."},
        },
    },
    [DIAG_CALLBACKS] = {
        .frames = 3,
        .title = {"Lousa: Funções como Valores", "Whiteboard: Functions as Values"},
        .captions = {
            {"1/3 O nome de uma função é um endereço. Quem o guarda pode chamá-la depois.",
             "1/3 The name of a function is an address. Whoever keeps it can call it later."},
            {"2/3 Tabela de despacho: o número escolhe a função. Confira o índice antes.",
             "2/3 Dispatch table: the number chooses the function. Check the index first."},
            {"3/3 Polimorfismo em C: cada rato aponta para a tabela de funções do seu ofício.",
             "3/3 Polymorphism in C: each rat points to the table of functions of its trade."},
        },
    },
    [DIAG_DATA] = {
        .frames = 2,
        .title = {"Lousa: AoS, SoA e Sistemas", "Whiteboard: AoS, SoA and Systems"},
        .captions = {
            {"1/2 Quem só olha a fome lê a coluna inteira, sem carregar id, energia e x junto.",
             "1/2 Whoever looks only at hunger reads the whole column, without carrying the rest."},
            {"2/2 Cada sistema passa por todos os ratos e faz uma coisa só. A ordem importa.",
             "2/2 Each system goes through all the rats and does one thing only. The order matters."},
        },
    },
    [DIAG_PASSING] = {
        .frames = 3,
        .title = {"Lousa: Valor, endereço e int **", "Whiteboard: Value, address and int **"},
        .captions = {
            {"1/3 Por valor: a função muda a cópia dela. A resposta só volta pelo return.",
             "1/3 By value: the function changes its copy. The answer only comes back by return."},
            {"2/3 Por endereço: a cópia do endereço leva ao mesmo lugar. *x muda o a de lá.",
             "2/3 By address: a copy of the address leads to the same place. *x changes a there."},
            {"3/3 Para mudar a seta de quem chamou, o endereço da seta: mais um asterisco.",
             "3/3 To change the caller's arrow, the address of the arrow: one more star."},
        },
    },
    [DIAG_TEXTS] = {
        .frames = 3,
        .title = {"Lousa: Textos, char * e char **", "Whiteboard: Texts, char * and char **"},
        .captions = {
            {"1/3 O texto acaba no primeiro 0. As casas depois dele não contam.",
             "1/3 The text ends at the first 0. The cells after it do not count."},
            {"2/3 Um char * pode apontar para o meio: dali em diante, é outro texto.",
             "2/3 A char * may point at the middle: from there on, it is another text."},
            {"3/3 Uma fila de char * é um char **. Trocar de lugar é trocar endereços.",
             "3/3 A row of char * is a char **. Changing places is swapping addresses."},
        },
    },
};

int diagram_frame_count(DiagramId id)
{
    if (id < 0 || id >= DIAG_COUNT) return 0;
    return metas[id].frames;
}

const char *diagram_title(DiagramId id, Lang lang)
{
    if (id < 0 || id >= DIAG_COUNT) return "";
    return metas[id].title[lang];
}

const char *diagram_caption(DiagramId id, int frame, Lang lang)
{
    if (id < 0 || id >= DIAG_COUNT) return "";
    int f = frame % metas[id].frames;
    if (f < 0) f += metas[id].frames;
    return metas[id].captions[f][lang];
}

DiagramId diagram_for_mission(const char *id)
{
    if (id == NULL) return DIAG_NONE;
    if (strcmp(id, "tipos") == 0 || strcmp(id, "acordar") == 0 || strcmp(id, "racao") == 0)
        return DIAG_TYPES;
    if (strcmp(id, "soma_v") == 0 || strcmp(id, "inverter") == 0 || strcmp(id, "buscar") == 0 ||
        strcmp(id, "ordenar") == 0 || strcmp(id, "ponteiro_v") == 0 || strcmp(id, "selecao") == 0 ||
        strcmp(id, "esteira") == 0)
        return DIAG_ARRAYS;
    if (strcmp(id, "grade") == 0 || strcmp(id, "mapa_din") == 0 || strcmp(id, "transposta") == 0 ||
        strcmp(id, "tela") == 0)
        return DIAG_MATRIX;
    if (strcmp(id, "endereco") == 0 || strcmp(id, "extremos") == 0 ||
        strcmp(id, "ficha") == 0 || strcmp(id, "turma") == 0)
        return DIAG_POINTERS;
    if (strcmp(id, "valor") == 0 || strcmp(id, "troca") == 0 || strcmp(id, "formas") == 0 ||
        strcmp(id, "seta") == 0 || strcmp(id, "cresce") == 0)
        return DIAG_PASSING;
    if (strcmp(id, "tamanho") == 0 || strcmp(id, "grita") == 0 || strcmp(id, "depois") == 0 ||
        strcmp(id, "nomes") == 0 || strcmp(id, "batismo") == 0 || strcmp(id, "apelido") == 0 ||
        strcmp(id, "recado") == 0 || strcmp(id, "cracha") == 0 || strcmp(id, "chamada") == 0 ||
        strcmp(id, "comando") == 0)
        return DIAG_TEXTS;
    if (strcmp(id, "duplica") == 0 || strcmp(id, "zerado") == 0 || strcmp(id, "filtro") == 0 ||
        strcmp(id, "lista") == 0 || strcmp(id, "intercala") == 0 || strcmp(id, "linhas") == 0 ||
        strcmp(id, "pascal") == 0)
        return DIAG_DYNAMIC;
    if (strcmp(id, "pilha") == 0 || strcmp(id, "arvore") == 0)
        return DIAG_MEMORY_MAP;
    if (strcmp(id, "fila") == 0 || strcmp(id, "labirinto") == 0 || strcmp(id, "rede") == 0 ||
        strcmp(id, "pesos") == 0 || strcmp(id, "estrela") == 0 || strcmp(id, "ilhas") == 0 ||
        strcmp(id, "boot") == 0)
        return DIAG_BFS;
    if (strcmp(id, "mdc") == 0 || strcmp(id, "degraus") == 0 || strcmp(id, "bolha") == 0 ||
        strcmp(id, "encaixe") == 0 || strcmp(id, "salto") == 0 || strcmp(id, "pivo") == 0 ||
        strcmp(id, "gavetas") == 0 || strcmp(id, "baldes") == 0)
        return DIAG_TRADEOFFS;
    if (strcmp(id, "saida") == 0 || strcmp(id, "area") == 0 || strcmp(id, "limita") == 0 || strcmp(id, "senha") == 0)
        return DIAG_FUNCTIONS;
    if (strcmp(id, "escada") == 0 || strcmp(id, "piramide") == 0 || strcmp(id, "losango") == 0)
        return DIAG_PATTERNS;
    if (strcmp(id, "turno") == 0 || strcmp(id, "metades") == 0 || strcmp(id, "cofre") == 0)
        return DIAG_THREADS;
    if (strcmp(id, "terminal") == 0 || strcmp(id, "portas") == 0 || strcmp(id, "habilidades") == 0 ||
        strcmp(id, "frequencia") == 0 || strcmp(id, "colonia") == 0 || strcmp(id, "visitadas") == 0)
        return DIAG_BITS;
    if (strcmp(id, "cada") == 0 || strcmp(id, "despacho") == 0 || strcmp(id, "maquina") == 0 ||
        strcmp(id, "eventos") == 0 || strcmp(id, "cerebro") == 0 || strcmp(id, "oficio") == 0 ||
        strcmp(id, "comparador") == 0)
        return DIAG_CALLBACKS;
    if (strcmp(id, "colunas") == 0 || strcmp(id, "sistemas") == 0 || strcmp(id, "lotes") == 0)
        return DIAG_DATA;
    if (strcmp(id, "carta") == 0)
        return DIAG_DYNAMIC;
    if (strcmp(id, "carga") == 0 || strcmp(id, "termometro") == 0 || strcmp(id, "generica") == 0)
        return DIAG_TYPES;
    return DIAG_NONE;
}

/* --- Compact Whiteboard Renderer (fits RatStudio's 36x7 Ctrl+E panel) --------- */

void diagram_draw_compact(Grid *g, int x, int y, int w, int h,
                          DiagramId id, int frame, Lang lang)
{
    if (g == NULL || id < 0 || id >= DIAG_COUNT || w < 26 || h < 6) return;
    int fc = diagram_frame_count(id);
    int f = ((frame % fc) + fc) % fc;

    const char *hdr = lang == LANG_EN ? "R-07 Whiteboard" : "Lousa do R-07";
    pen_box(g, x, y, w, h, hdr, PAL_NOTE, x, y, w, h);

    int ix = x + 2, iw = w - 4;
    switch (id) {
    case DIAG_TYPES:
        pen_print(g, ix, y + 1, "char[1B] int[4B] double[8B]", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 2, "int:    7 / 2     = 3", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 3, "double: (double)7/2 = 3.5", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 4, "'A'==65  sizeof(int)==4", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_ARRAYS:
        pen_print(g, ix, y + 1, "0x1000  0x1004  0x1008", diagram_ink(PAL_DIM), x, y, w, h);
        pen_print(g, ix, y + 2, "[ 10 ]  [ 20 ]  [ 30 ]", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 3, " v[0]    v[1]    v[2]", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 4, "v[i] == *(v + i) · +4B/int", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        break;
    case DIAG_MATRIX:
        pen_print(g, ix, y + 1, "m[y][x]  0  1  2   (W=3)", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 2, "  y=0   [4][1][7]", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 3, "  y=1   [2][9][3] <- y*W+x", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "nbr: (y-1,x)(y+1,x)(y,x±1)" : "viz: (y-1,x)(y+1,x)(y,x±1)",
                      diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_POINTERS:
        pen_print(g, ix, y + 1, "0x1000         0x1004", diagram_ink(PAL_DIM), x, y, w, h);
        pen_print(g, ix, y + 2, f == 2 ? "[ 25 ] ◂────── [0x1000]" : "[ 10 ] ◂────── [0x1000]",
                      diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 3, " int x          int *p=&x", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "*p = 25 updates x at 0x1000" : "*p = 25 muda x lá em 0x1000",
                      diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        break;
    case DIAG_MEMORY_MAP:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "0x1000 STACK  (freed on ret)" : "0x1000 PILHA  (some no return)",
                      diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "0x6000 GLOBAL (whole run)" : "0x6000 GLOBAIS (programa todo)",
                      diagram_ink(PAL_DIM), x, y, w, h);
        pen_print(g, ix, y + 3, "0x8000 HEAP   (malloc -> free)", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "F7 shows every box live!" : "F7 mostra cada caixa ao vivo!",
                      diagram_ink(PAL_SIGNAL), x, y, w, h);
        break;
    case DIAG_DYNAMIC:
        pen_print(g, ix, y + 1, "malloc(n*4) -> [?][?][?][?]", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 2, "calloc(n,4) -> [0][0][0][0]", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "Always pair with free(p)!" : "Sempre devolva com free(p)!", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "Heap lives across return." : "Heap sobrevive ao return.", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_BFS:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "0 1 # .   Q: (0,0)->(0,1)" : "0 1 # .   Fila: (0,0)->(0,1)",
                      diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 2, "1 2 # .   dist[ny][nx]=d+1", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "2 3 4 ♦   1st hit = shortest!" : "2 3 4 ♦   1ª visita = menor!",
                      diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, "DX={0,1,0,-1} DY={-1,0,1,0}", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_RATVM_VS_GCC:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "RatVM: C17 sandbox + bounds" : "RatVM: C17 sandbox + limites",
                      diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "GCC  : native binary + OS" : "GCC  : binário nativo + SO",
                      diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "Not 1:1, yet C habits transfer" : "Não é 1:1, mas o C transfere!", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, "docs/C17.md", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_TRADEOFFS:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "Clarity <-> Steps <-> Memory" : "Clareza <-> Passos <-> Memória", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "Loop vs Rec · Stack vs Heap" : "Laço vs Rec · Pilha vs Heap", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "Many valid paths exist!" : "Vários caminhos funcionam!", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "Compare steps in F5 & F7." : "Compare passos em F5 e F7.", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_FUNCTIONS:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "system  -> main() -> area(3,4)" : "sistema -> main() -> area(3,4)", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "system  <- 0      <- 12" : "sistema <- 0      <- 12", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "return 0 = it went well" : "return 0 = deu certo", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "static = remembers next time" : "static = lembra na próxima vez", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_PATTERNS:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "  *    i=0  spaces 2   * 1" : "  *    i=0  espaços 2  * 1", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? " ***   i=1  spaces 1   * 3" : " ***   i=1  espaços 1  * 3", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "*****  i=2  spaces 0   * 5" : "*****  i=2  espaços 0  * 5", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 4, "n=3         n-1-i      2*i+1", diagram_ink(PAL_AMBER), x, y, w, h);
        break;
    case DIAG_THREADS:
        pen_print(g, ix, y + 1, "main ──create───────join──", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 2, "          └─ thread ─┘", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "lock > one at a time > unlock" : "lock > uma por vez > unlock", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "no order = data race" : "sem ordem = corrida de dados", diagram_ink(PAL_FAULT), x, y, w, h);
        break;
    case DIAG_BITS:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "rat |=  f   lights" : "rato |=  f   acende", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "rat &= ~f   puts out" : "rato &= ~f   apaga", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "rat ^=  f   flips" : "rato ^=  f   inverte", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "x >> 4 & 7  takes a field out" : "x >> 4 & 7   tira um campo", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_CALLBACKS:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "int (*f)(int) = twice;" : "int (*f)(int) = dobra;", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "f [ 0x100 ] ──> twice(x)" : "f [ 0x100 ] ──> dobra(x)", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "f(3)         calls the function" : "f(3)          chama a função", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "table[order](r)     chooses" : "tabela[ordem](r)   escolhe", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_DATA:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "AoS [id HUNGER x][id HUNGER x]" : "AoS [id FOME x][id FOME x]..", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "SoA id     [1][2][3][4].." : "SoA id   [1][2][3][4]..", diagram_ink(PAL_DIM), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "    hunger [3][7][1][9].." : "    fome [3][7][1][9]..", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "rat i is cell i of them all" : "o rato i é a casa i de todas", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        break;
    case DIAG_PASSING:
        pen_print(g, ix, y + 1, lang == LANG_EN ? "f(a)    int x    its own copy" : "f(a)    int x    muda a cópia", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 2, lang == LANG_EN ? "f(&a)   int *x   *x is a" : "f(&a)   int *x   *x é o a", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "f(&p)   int **x  *x is arrow p" : "f(&p)   int **x  *x é a seta p", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "every parameter is a copy" : "todo parâmetro é uma cópia", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_TEXTS:
        pen_print(g, ix, y + 1, "[r][a][t][o][0]   0 = '\\0'", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, ix, y + 2, " s     s + 2 ──> \"to\"", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, ix, y + 3, lang == LANG_EN ? "names[1]     a text: char *" : "nomes[1]     um texto: char *", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, ix, y + 4, lang == LANG_EN ? "names[1][0]  a letter: char" : "nomes[1][0]  uma letra: char", diagram_ink(PAL_DIM), x, y, w, h);
        break;
    default: break;
    }
    (void)iw;
}
