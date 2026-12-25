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

/* The missions of each diagram, by id. */
static const char *const missions[DIAG_COUNT] = {
    [DIAG_TYPES] = "tipos acordar racao carga termometro generica",
    [DIAG_ARRAYS] = "soma_v inverter buscar ordenar ponteiro_v selecao esteira",
    [DIAG_MATRIX] = "grade mapa_din transposta tela",
    [DIAG_POINTERS] = "endereco extremos ficha turma",
    [DIAG_PASSING] = "valor troca formas seta cresce",
    [DIAG_TEXTS] = "tamanho grita depois nomes batismo apelido recado cracha chamada comando",
    [DIAG_DYNAMIC] = "duplica zerado filtro lista intercala linhas pascal carta",
    [DIAG_MEMORY_MAP] = "pilha arvore",
    [DIAG_BFS] = "fila labirinto rede pesos estrela ilhas boot",
    [DIAG_TRADEOFFS] = "mdc degraus bolha encaixe salto pivo gavetas baldes",
    [DIAG_FUNCTIONS] = "saida area limita senha",
    [DIAG_PATTERNS] = "escada piramide losango",
    [DIAG_THREADS] = "turno metades cofre",
    [DIAG_BITS] = "terminal portas habilidades frequencia colonia visitadas",
    [DIAG_CALLBACKS] = "cada despacho maquina eventos cerebro oficio comparador",
    [DIAG_DATA] = "colunas sistemas lotes",
};

/* Is the word one of the list, separated by spaces? */
static bool listed(const char *words, const char *word)
{
    const size_t n = strlen(word);
    for (const char *at = words; n > 0 && (at = strstr(at, word)) != NULL; at += n) {
        if ((at == words || at[-1] == ' ') && (at[n] == ' ' || at[n] == 0)) {
            return true;
        }
    }
    return false;
}

DiagramId diagram_for_mission(const char *id)
{
    for (int d = 0; id != NULL && d < DIAG_COUNT; d++) {
        if (missions[d] != NULL && listed(missions[d], id)) {
            return (DiagramId)d;
        }
    }
    return DIAG_NONE;
}

/* --- Compact Whiteboard Renderer (fits RatStudio's 36x7 Ctrl+E panel) --------- */

#define COMPACT_LINES 4
#define BOTH(text) {text, text}

typedef struct {
    const char *text[LANG_COUNT];
    PaletteIndex ink;
} CompactLine;

static const CompactLine compact[DIAG_COUNT][COMPACT_LINES] = {
    [DIAG_TYPES] = {
        {BOTH("char[1B] int[4B] double[8B]"), PAL_AMBER},
        {BOTH("int:    7 / 2     = 3"), PAL_PHOSPHOR},
        {BOTH("double: (double)7/2 = 3.5"), PAL_SIGNAL},
        {BOTH("'A'==65  sizeof(int)==4"), PAL_DIM},
    },
    [DIAG_ARRAYS] = {
        {BOTH("0x1000  0x1004  0x1008"), PAL_DIM},
        {BOTH("[ 10 ]  [ 20 ]  [ 30 ]"), PAL_SIGNAL},
        {BOTH(" v[0]    v[1]    v[2]"), PAL_AMBER},
        {BOTH("v[i] == *(v + i) · +4B/int"), PAL_PHOSPHOR},
    },
    [DIAG_MATRIX] = {
        {BOTH("m[y][x]  0  1  2   (W=3)"), PAL_AMBER},
        {BOTH("  y=0   [4][1][7]"), PAL_PHOSPHOR},
        {BOTH("  y=1   [2][9][3] <- y*W+x"), PAL_SIGNAL},
        {{"viz: (y-1,x)(y+1,x)(y,x±1)", "nbr: (y-1,x)(y+1,x)(y,x±1)"}, PAL_DIM},
    },
    [DIAG_POINTERS] = {
        {BOTH("0x1000         0x1004"), PAL_DIM},
        {BOTH("[ 10 ] ◂────── [0x1000]"), PAL_SIGNAL},
        {BOTH(" int x          int *p=&x"), PAL_AMBER},
        {{"*p = 25 muda x lá em 0x1000", "*p = 25 updates x at 0x1000"}, PAL_PHOSPHOR},
    },
    [DIAG_MEMORY_MAP] = {
        {{"0x1000 PILHA  (some no return)", "0x1000 STACK  (freed on ret)"}, PAL_PHOSPHOR},
        {{"0x6000 GLOBAIS (programa todo)", "0x6000 GLOBAL (whole run)"}, PAL_DIM},
        {BOTH("0x8000 HEAP   (malloc -> free)"), PAL_AMBER},
        {{"F7 mostra cada caixa ao vivo!", "F7 shows every box live!"}, PAL_SIGNAL},
    },
    [DIAG_DYNAMIC] = {
        {BOTH("malloc(n*4) -> [?][?][?][?]"), PAL_AMBER},
        {BOTH("calloc(n,4) -> [0][0][0][0]"), PAL_SIGNAL},
        {{"Sempre devolva com free(p)!", "Always pair with free(p)!"}, PAL_PHOSPHOR},
        {{"Heap sobrevive ao return.", "Heap lives across return."}, PAL_DIM},
    },
    [DIAG_BFS] = {
        {{"0 1 # .   Fila: (0,0)->(0,1)", "0 1 # .   Q: (0,0)->(0,1)"}, PAL_SIGNAL},
        {BOTH("1 2 # .   dist[ny][nx]=d+1"), PAL_AMBER},
        {{"2 3 4 ♦   1ª visita = menor!", "2 3 4 ♦   1st hit = shortest!"}, PAL_PHOSPHOR},
        {BOTH("DX={0,1,0,-1} DY={-1,0,1,0}"), PAL_DIM},
    },
    [DIAG_RATVM_VS_GCC] = {
        {{"RatVM: C17 sandbox + limites", "RatVM: C17 sandbox + bounds"}, PAL_SIGNAL},
        {{"GCC  : binário nativo + SO", "GCC  : native binary + OS"}, PAL_AMBER},
        {{"Não é 1:1, mas o C transfere!", "Not 1:1, yet C habits transfer"}, PAL_PHOSPHOR},
        {BOTH("docs/C17.md"), PAL_DIM},
    },
    [DIAG_TRADEOFFS] = {
        {{"Clareza <-> Passos <-> Memória", "Clarity <-> Steps <-> Memory"}, PAL_SIGNAL},
        {{"Laço vs Rec · Pilha vs Heap", "Loop vs Rec · Stack vs Heap"}, PAL_AMBER},
        {{"Vários caminhos funcionam!", "Many valid paths exist!"}, PAL_PHOSPHOR},
        {{"Compare passos em F5 e F7.", "Compare steps in F5 & F7."}, PAL_DIM},
    },
    [DIAG_FUNCTIONS] = {
        {{"sistema -> main() -> area(3,4)", "system  -> main() -> area(3,4)"}, PAL_AMBER},
        {{"sistema <- 0      <- 12", "system  <- 0      <- 12"}, PAL_SIGNAL},
        {{"return 0 = deu certo", "return 0 = it went well"}, PAL_PHOSPHOR},
        {{"static = lembra na próxima vez", "static = remembers next time"}, PAL_DIM},
    },
    [DIAG_PATTERNS] = {
        {{"  *    i=0  espaços 2  * 1", "  *    i=0  spaces 2   * 1"}, PAL_SIGNAL},
        {{" ***   i=1  espaços 1  * 3", " ***   i=1  spaces 1   * 3"}, PAL_SIGNAL},
        {{"*****  i=2  espaços 0  * 5", "*****  i=2  spaces 0   * 5"}, PAL_SIGNAL},
        {BOTH("n=3         n-1-i      2*i+1"), PAL_AMBER},
    },
    [DIAG_THREADS] = {
        {BOTH("main ──create───────join──"), PAL_SIGNAL},
        {BOTH("          └─ thread ─┘"), PAL_AMBER},
        {{"lock > uma por vez > unlock", "lock > one at a time > unlock"}, PAL_PHOSPHOR},
        {{"sem ordem = corrida de dados", "no order = data race"}, PAL_FAULT},
    },
    [DIAG_BITS] = {
        {{"rato |=  f   acende", "rat |=  f   lights"}, PAL_SIGNAL},
        {{"rato &= ~f   apaga", "rat &= ~f   puts out"}, PAL_AMBER},
        {{"rato ^=  f   inverte", "rat ^=  f   flips"}, PAL_PHOSPHOR},
        {{"x >> 4 & 7   tira um campo", "x >> 4 & 7  takes a field out"}, PAL_DIM},
    },
    [DIAG_CALLBACKS] = {
        {{"int (*f)(int) = dobra;", "int (*f)(int) = twice;"}, PAL_AMBER},
        {{"f [ 0x100 ] ──> dobra(x)", "f [ 0x100 ] ──> twice(x)"}, PAL_SIGNAL},
        {{"f(3)          chama a função", "f(3)         calls the function"}, PAL_PHOSPHOR},
        {{"tabela[ordem](r)   escolhe", "table[order](r)     chooses"}, PAL_DIM},
    },
    [DIAG_DATA] = {
        {{"AoS [id FOME x][id FOME x]..", "AoS [id HUNGER x][id HUNGER x]"}, PAL_AMBER},
        {{"SoA id   [1][2][3][4]..", "SoA id     [1][2][3][4].."}, PAL_DIM},
        {{"    fome [3][7][1][9]..", "    hunger [3][7][1][9].."}, PAL_SIGNAL},
        {{"o rato i é a casa i de todas", "rat i is cell i of them all"}, PAL_PHOSPHOR},
    },
    [DIAG_PASSING] = {
        {{"f(a)    int x    muda a cópia", "f(a)    int x    its own copy"}, PAL_AMBER},
        {{"f(&a)   int *x   *x é o a", "f(&a)   int *x   *x is a"}, PAL_SIGNAL},
        {{"f(&p)   int **x  *x é a seta p", "f(&p)   int **x  *x is arrow p"}, PAL_PHOSPHOR},
        {{"todo parâmetro é uma cópia", "every parameter is a copy"}, PAL_DIM},
    },
    [DIAG_TEXTS] = {
        {BOTH("[r][a][t][o][0]   0 = '\\0'"), PAL_SIGNAL},
        {BOTH(" s     s + 2 ──> \"to\""), PAL_AMBER},
        {{"nomes[1]     um texto: char *", "names[1]     a text: char *"}, PAL_PHOSPHOR},
        {{"nomes[1][0]  uma letra: char", "names[1][0]  a letter: char"}, PAL_DIM},
    },
};

/* The one board that moves: *p = 25 changes the box p points to. */
static const char *compact_text(DiagramId id, int line, int frame, Lang lang)
{
    if (id == DIAG_POINTERS && line == 1 && frame == 2) {
        return "[ 25 ] ◂────── [0x1000]";
    }
    return compact[id][line].text[lang];
}

void diagram_draw_compact(Grid *g, int x, int y, int w, int h,
                          DiagramId id, int frame, Lang lang)
{
    if (g == NULL || id < 0 || id >= DIAG_COUNT || w < 26 || h < 6) return;
    int fc = diagram_frame_count(id);
    int f = ((frame % fc) + fc) % fc;

    const char *hdr = lang == LANG_EN ? "R-07 Whiteboard" : "Lousa do R-07";
    pen_box(g, x, y, w, h, hdr, PAL_NOTE, x, y, w, h);
    for (int i = 0; i < COMPACT_LINES; i++) {
        pen_print(g, x + 2, y + 1 + i, compact_text(id, i, f, lang), diagram_ink(compact[id][i].ink), x, y, w, h);
    }
}
