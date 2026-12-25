#include "guide/trail.h"

#include "arena/fields.h"

typedef struct {
    StageKind kind;
    const char *id;
    int act;
    const char *idea[LANG_COUNT];
} Step;

static const Step steps[] = {
    {STAGE_MISSION, "acordar", 1, {"variável e conta", "variable and sum"}},
    {STAGE_MISSION, "racao", 1, {"ler() e divisão", "ler() and division"}},
    {STAGE_FIELD, "passo", 1, {"chamar: move(dir)", "calling: move(dir)"}},
    {STAGE_MISSION, "porta", 1, {"if, else if, else", "if, else if, else"}},
    {STAGE_FIELD, "curva", 1, {"if com look()", "if with look()"}},
    {STAGE_FIELD, "entrega", 1, {"if dentro de if", "if inside if"}},
    {STAGE_MISSION, "saida", 1, {"main() e return 0", "main() and return 0"}},
    {STAGE_MISSION, "tipos", 1, {"char, double e sizeof", "char, double & sizeof"}},
    {STAGE_MISSION, "ronda", 2, {"for: repetir n vezes", "for: repeat n times"}},
    {STAGE_MISSION, "alarme", 2, {"while: até parar", "while: until it stops"}},
    {STAGE_MISSION, "maior", 2, {"guardar o maior", "keeping the largest"}},
    {STAGE_MISSION, "escada", 2, {"laço dentro de laço", "loop inside loop"}},
    {STAGE_MISSION, "piramide", 2, {"espaços e fórmula", "spaces and a formula"}},
    {STAGE_MISSION, "terminal", 2, {"bits: << e |", "bits: << and |"}},
    {STAGE_FIELD, "dentes", 2, {"for e attack(dir)", "for and attack(dir)"}},
    {STAGE_MISSION, "area", 3, {"a primeira função", "the first function"}},
    {STAGE_MISSION, "limita", 3, {"função com return", "function with return"}},
    {STAGE_MISSION, "valor", 3, {"o parâmetro é cópia", "a parameter is a copy"}},
    {STAGE_MISSION, "salas", 3, {"outro arquivo: .h", "another file: .h"}},
    {STAGE_MISSION, "mdc", 3, {"função e resto %", "function and % rest"}},
    {STAGE_MISSION, "losango", 3, {"função void, 2 usos", "void function, 2 uses"}},
    {STAGE_MISSION, "senha", 3, {"variável static", "static variable"}},
    {STAGE_MISSION, "quadrado", 3, {"macro é texto", "a macro is text"}},
    {STAGE_MISSION, "portas", 3, {"máscara: a & b", "a mask: a & b"}},
    {STAGE_FIELD, "caminho", 3, {"função que decide", "a deciding function"}},
    {STAGE_MISSION, "soma_v", 4, {"vetor: ler e somar", "array: store and sum"}},
    {STAGE_MISSION, "inverter", 4, {"vetor: ao contrário", "array: backwards"}},
    {STAGE_MISSION, "buscar", 4, {"busca linear e -1", "linear search and -1"}},
    {STAGE_MISSION, "esteira", 4, {"função muda o vetor", "a function edits it"}},
    {STAGE_MISSION, "ordenar", 4, {"trocar vizinhos", "swapping neighbors"}},
    {STAGE_MISSION, "grade", 4, {"matriz 2D: m[y][x]", "2D matrix: m[y][x]"}},
    {STAGE_MISSION, "transposta", 4, {"linha vira coluna", "rows turn to columns"}},
    {STAGE_MISSION, "tela", 4, {"matriz de char", "a matrix of char"}},
    {STAGE_MISSION, "tamanho", 4, {"texto acaba em '\\0'", "text ends in '\\0'"}},
    {STAGE_MISSION, "habilidades", 4, {"flags: |= &= ~ ^=", "flags: |= &= ~ ^="}},
    {STAGE_MISSION, "frequencia", 4, {"campos: >> e máscara", "fields: >> and mask"}},
    {STAGE_FIELD, "rota", 4, {"vetor como plano", "array as a plan"}},
    {STAGE_MISSION, "endereco", 5, {"ponteiro: &x e *p", "pointer: &x and *p"}},
    {STAGE_MISSION, "troca", 5, {"trocar com *a e *b", "swap with *a and *b"}},
    {STAGE_MISSION, "formas", 5, {"por valor e endereço", "by value, by address"}},
    {STAGE_MISSION, "extremos", 5, {"responder por *p", "answering by *p"}},
    {STAGE_MISSION, "ponteiro_v", 5, {"ponteiros em vetor", "pointer arithmetic"}},
    {STAGE_MISSION, "grita", 5, {"char * anda no texto", "char * walks a text"}},
    {STAGE_MISSION, "depois", 5, {"char * no meio e NULL", "char * inside, NULL"}},
    {STAGE_MISSION, "seta", 5, {"int **: mudar a seta", "int **: move an arrow"}},
    {STAGE_MISSION, "nomes", 5, {"char **: uma lista", "char **: a list"}},
    {STAGE_MISSION, "cada", 5, {"função como valor", "a function as a value"}},
    {STAGE_FIELD, "radar", 5, {"ponteiros no mapa", "pointers on the map"}},
    {STAGE_FIELD, "bilhete", 5, {"char ** como roteiro", "char ** as a script"}},
    {STAGE_MISSION, "duplica", 6, {"malloc", "malloc"}},
    {STAGE_MISSION, "zerado", 6, {"calloc zerado + free", "zeroed calloc + free"}},
    {STAGE_MISSION, "filtro", 6, {"free, sem vazar", "free, no leaks"}},
    {STAGE_MISSION, "mapa_din", 6, {"grade dinâmica y*w+x", "dynamic grid y*w+x"}},
    {STAGE_MISSION, "linhas", 6, {"int **: malloc duplo", "int **: two mallocs"}},
    {STAGE_MISSION, "pascal", 6, {"linhas desiguais", "rows of many sizes"}},
    {STAGE_MISSION, "batismo", 6, {"char **: texto novo", "char **: a new text"}},
    {STAGE_MISSION, "cresce", 6, {"int ** e realloc", "int ** and realloc"}},
    {STAGE_MISSION, "generica", 6, {"void * e bytes", "void * and bytes"}},
    {STAGE_FIELD, "migalhas", 6, {"tudo junto", "all together"}},
    {STAGE_FIELD, "desvio", 7, {"andar sem mapa", "walking without a map"}},
    {STAGE_MISSION, "apelido", 7, {"textos: vetor de char", "texts: a char array"}},
    {STAGE_MISSION, "recado", 7, {"texto: até o 0", "text: up to the 0"}},
    {STAGE_MISSION, "cracha", 7, {"texto: juntar dois", "text: joining two"}},
    {STAGE_MISSION, "chamada", 7, {"char **: ordenar", "char **: sorting"}},
    {STAGE_MISSION, "comando", 7, {"argc e argv", "argc and argv"}},
    {STAGE_MISSION, "ficha", 7, {"struct: campos", "struct: fields"}},
    {STAGE_MISSION, "turma", 7, {"vetor de structs", "an array of structs"}},
    {STAGE_MISSION, "carga", 7, {"union e etiqueta", "union and a label"}},
    {STAGE_MISSION, "termometro", 7, {"strict aliasing", "strict aliasing"}},
    {STAGE_MISSION, "carta", 7, {"vetor no fim: v[]", "array at the end: v[]"}},
    {STAGE_MISSION, "colonia", 7, {"2 bits por rato", "2 bits per rat"}},
    {STAGE_MISSION, "pilha", 7, {"pilha: o último sai", "stack: last one out"}},
    {STAGE_MISSION, "rede", 7, {"DFS com pilha", "DFS with a stack"}},
    {STAGE_MISSION, "ilhas", 7, {"grafo: os pedaços", "graph: its pieces"}},
    {STAGE_FIELD, "fio", 7, {"pilha de passos", "a stack of steps"}},
    {STAGE_MISSION, "fila", 7, {"fila: o 1º sai", "queue: first one out"}},
    {STAGE_MISSION, "labirinto", 7, {"BFS na grade (fila)", "grid BFS (queue)"}},
    {STAGE_FIELD, "busca", 7, {"BFS com fila", "BFS with a queue"}},
    {STAGE_MISSION, "visitadas", 7, {"bitset de visitas", "a bitset of visits"}},
    {STAGE_MISSION, "boot", 7, {"grafo: quem vem antes", "graph: who goes first"}},
    {STAGE_MISSION, "tabela", 7, {"tabela: já vi este?", "table: seen before?"}},
    {STAGE_MISSION, "lista", 7, {"lista encadeada", "linked list"}},
    {STAGE_MISSION, "arvore", 7, {"árvore e recursão", "tree and recursion"}},
    {STAGE_MISSION, "triagem", 7, {"heap: o maior à mão", "heap: largest at hand"}},
    {STAGE_MISSION, "pesos", 7, {"Dijkstra: custo", "Dijkstra: cost"}},
    {STAGE_MISSION, "estrela", 7, {"A*: custo e distância", "A*: cost and distance"}},
    {STAGE_MISSION, "cabos", 7, {"grafo: ligar tudo", "graph: joining all"}},
    {STAGE_FIELD, "achados", 7, {"dar nota e escolher", "a note, then a choice"}},
    {STAGE_MISSION, "despacho", 8, {"tabela de despacho", "a dispatch table"}},
    {STAGE_FIELD, "ordens", 8, {"Command: ordens", "Command: orders"}},
    {STAGE_MISSION, "humor", 8, {"enum e typedef", "enum and typedef"}},
    {STAGE_MISSION, "maquina", 8, {"estado é função", "a state is a function"}},
    {STAGE_FIELD, "estados", 8, {"State: estados", "State: states"}},
    {STAGE_FIELD, "reflexos", 8, {"tabela de estados", "a table of states"}},
    {STAGE_MISSION, "eventos", 8, {"callback e void *", "callback and void *"}},
    {STAGE_FIELD, "alarme", 8, {"Observer: avisar", "Observer: telling"}},
    {STAGE_MISSION, "cerebro", 8, {"devolver uma função", "returning a function"}},
    {STAGE_FIELD, "planos", 8, {"Strategy: planos", "Strategy: plans"}},
    {STAGE_MISSION, "oficio", 8, {"polimorfismo em C", "polymorphism in C"}},
    {STAGE_FIELD, "papeis", 8, {"papéis dinâmicos", "dynamic roles"}},
    {STAGE_MISSION, "diario", 8, {"função variádica: ...", "variadic: ..."}},
    {STAGE_FIELD, "forte", 8, {"reparo e reforço", "repair and reinforce"}},
    {STAGE_FIELD, "vigia", 8, {"armadilha e mochila", "trap and bag"}},
    {STAGE_FIELD, "folego", 8, {"entrega e fôlego", "delivery and breath"}},
    {STAGE_FIELD, "remessa", 8, {"carga e recrutamento", "cargo and recruiting"}},
    {STAGE_FIELD, "rodadas", 8, {"o evento muda o mapa", "the map changes"}},
    {STAGE_MISSION, "bolha", 9, {"bolha: até 0 trocas", "bubble: until 0 swaps"}},
    {STAGE_MISSION, "selecao", 9, {"seleção: o menor", "selection: smallest"}},
    {STAGE_MISSION, "encaixe", 9, {"inserção", "insertion"}},
    {STAGE_MISSION, "salto", 9, {"shell: aos saltos", "shell: in leaps"}},
    {STAGE_MISSION, "intercala", 9, {"merge, com malloc", "merge, with malloc"}},
    {STAGE_MISSION, "pivo", 9, {"quick: dividir", "quick: splitting"}},
    {STAGE_MISSION, "gavetas", 9, {"contagem", "counting"}},
    {STAGE_MISSION, "baldes", 9, {"baldes por faixa", "buckets by range"}},
    {STAGE_MISSION, "comparador", 9, {"ordem por callback", "order by callback"}},
    {STAGE_MISSION, "degraus", 9, {"memoização", "memoization"}},
    {STAGE_MISSION, "colunas", 9, {"AoS e SoA", "AoS and SoA"}},
    {STAGE_MISSION, "sistemas", 9, {"sistemas em colunas", "systems on columns"}},
    {STAGE_MISSION, "lotes", 9, {"callback por lote", "callback per batch"}},
    {STAGE_MISSION, "turno", 10, {"criar e esperar", "create and join"}},
    {STAGE_MISSION, "metades", 10, {"dividir o trabalho", "splitting the work"}},
    {STAGE_MISSION, "cofre", 10, {"mutex", "mutex"}},
    {STAGE_MISSION, "celula", 11, {"uma célula da tela", "a cell of the screen"}},
    {STAGE_MISSION, "escreve", 11, {"a tela é memória", "the screen is memory"}},
    {STAGE_MISSION, "numero", 11, {"número sem printf", "number, no printf"}},
    {STAGE_MISSION, "rola", 11, {"rolar a tela", "scrolling the screen"}},
    {STAGE_MISSION, "panico", 11, {"parar e dizer onde", "stop and say where"}},
    {STAGE_MISSION, "entrada", 11, {"quem atende", "who answers"}},
    {STAGE_MISSION, "relogio", 11, {"contar batidas", "counting ticks"}},
    {STAGE_MISSION, "tecla", 11, {"da tecla à letra", "from key to letter"}},
    {STAGE_MISSION, "paginas", 11, {"o mapa da memória", "the memory map"}},
    {STAGE_MISSION, "quadro", 11, {"um bit por página", "one bit per page"}},
    {STAGE_MISSION, "kmalloc", 11, {"repartir uma página", "sharing out a page"}},
    {STAGE_MISSION, "kfree", 11, {"devolver e juntar", "give back and join"}},
    {STAGE_MISSION, "prepara", 11, {"tarefa é uma pilha", "a task is a stack"}},
    {STAGE_MISSION, "proxima", 11, {"escalonar", "scheduling"}},
    {STAGE_MISSION, "edita", 11, {"editar uma linha", "editing a line"}},
    {STAGE_MISSION, "separa", 11, {"argv por dentro", "argv from inside"}},
    {STAGE_MISSION, "executa", 11, {"tabela de comandos", "a command table"}},
    {STAGE_MISSION, "mapeia", 11, {"tabelas de páginas", "page tables"}},
    {STAGE_MISSION, "traduz", 11, {"virtual para físico", "virtual to physical"}},
    {STAGE_MISSION, "falta", 11, {"falta de página", "page fault"}},
    {STAGE_MISSION, "pedido", 11, {"falar com o disco", "talking to a disk"}},
    {STAGE_MISSION, "carrega", 11, {"carregar um programa", "loading a program"}},
};

int trail_count(void)
{
    return (int)(sizeof steps / sizeof steps[0]);
}

Stage trail_at(int i)
{
    const Step *s = &steps[i];
    bool field = s->kind == STAGE_FIELD;
    int index = field ? field_find(s->id) : mission_find(s->id);
    const char *const *title = field ? field_at(index)->title : mission_at(index)->title;
    return (Stage){s->kind, index, s->act, {s->idea[0], s->idea[1]}, {title[0], title[1]}};
}

const char *trail_title(int i)
{
    Stage s = trail_at(i);
    return s.title[i18n_lang()];
}

const char *trail_idea(int i)
{
    return steps[i].idea[i18n_lang()];
}

int trail_of(StageKind kind, int index)
{
    for (int i = 0; i < trail_count(); i++) {
        Stage s = trail_at(i);
        if (s.kind == kind && s.index == index) {
            return i;
        }
    }
    return 0;
}

bool trail_done(const Brain *b, int i)
{
    Stage s = trail_at(i);
    return s.kind == STAGE_FIELD ? b->fields[s.index].wins > 0 : b->missions[s.index].passes > 0;
}

int trail_done_count(const Brain *b)
{
    int n = 0;
    for (int i = 0; i < trail_count(); i++) {
        n += trail_done(b, i);
    }
    return n;
}

int trail_first_open(const Brain *b)
{
    for (int i = 0; i < trail_count(); i++) {
        if (!trail_done(b, i)) {
            return i;
        }
    }
    return -1;
}
