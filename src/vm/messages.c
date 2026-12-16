#include "vm/messages.h"

#include <string.h>

#include "core/i18n.h"

static const VmMessage table[] = {
    /* labels and pieces of other messages */
    {"erro", "error"},
    {"aviso", "warning"},
    {"fim do arquivo", "end of file"},
    {"o parâmetro '%s'", "parameter '%s'"},
    {"o argumento de free", "the argument of free"},
    {"o elemento do vetor", "the array element"},
    {"o destino", "the destination"},
    {"o retorno da função", "the function's return"},

    /* types and expressions */
    {"a RatVM não conhece 'void **'", "the RatVM does not know 'void **'"},
    {"a RatVM conhece até 'int **'", "the RatVM goes up to 'int **'"},
    {"'%s' é void e não devolve valor para usar numa expressão", "'%s' is void and returns no value to use in an expression"},
    {"tipos incompatíveis: %s é '%s' e recebeu '%s'", "incompatible types: %s is '%s' and got '%s'"},
    {"'%s' precisa de int, e recebeu '%s'", "'%s' needs an int, and got '%s'"},
    {"'void *' não diz o tipo do que guarda: passe para um 'int *' antes de usar",
     "'void *' does not say what it points to: put it in an 'int *' before using it"},
    {"só um ponteiro pode ser seguido com '*' ou '[]', e isto é '%s'",
     "only a pointer can be followed with '*' or '[]', and this is '%s'"},
    {"aritmética com 'void *': a RatVM não sabe o tamanho do elemento",
     "arithmetic on 'void *': the RatVM does not know the size of the element"},
    {"'%s' espera %d argumento(s) e recebeu %d", "'%s' expects %d argument(s) and got %d"},
    {"'%s' é uma variável, não uma função", "'%s' is a variable, not a function"},
    {"a função '%s' não foi declarada (falta um protótipo ou um #include?)",
     "function '%s' was not declared (is a prototype or an #include missing?)"},
    {"'%s' pode não ter sido inicializada", "'%s' may be uninitialized"},
    {"'%s' não foi declarado neste escopo (use: int %s = ...;)", "'%s' was not declared in this scope (use: int %s = ...;)"},
    {"'%s' não foi declarado neste escopo", "'%s' was not declared in this scope"},
    {"conversão de '%s' para '%s' não existe na RatVM", "the RatVM has no conversion from '%s' to '%s'"},
    {"esperava uma expressão antes de '%s'", "expected an expression before '%s'"},
    {"só um vetor ou um ponteiro aceita '[]', e isto é '%s'", "only an array or a pointer takes '[]', and this is '%s'"},
    {"'void' não tem tamanho", "'void' has no size"},
    {"'&' pega o endereço de uma variável: &nome", "'&' takes the address of a variable: &name"},
    {"'%s' é um vetor e já vale o endereço do primeiro elemento: tire o '&'",
     "'%s' is an array, already the address of its first element: remove the '&'"},
    {"expressão sem efeito: só '*p', 'v[i]' ou uma variável recebem valor",
     "expression without effect: only '*p', 'v[i]' or a variable can be given a value"},
    {"operação inválida entre '%s' e '%s'", "invalid operation between '%s' and '%s'"},
    {"comparação entre '%s' e '%s'", "comparison between '%s' and '%s'"},
    {"os dois lados de '? :' têm tipos diferentes: '%s' e '%s'", "the two sides of '? :' have different types: '%s' and '%s'"},

    /* text and files */
    {"#include \"%s\": use um caminho dentro do projeto", "#include \"%s\": use a path inside the project"},
    {"%s: arquivo não encontrado no projeto", "%s: file not found in the project"},
    {"#include aninhado demais (um arquivo inclui a si mesmo?)", "#include nested too deeply (does a file include itself?)"},
    {"#include sem o \" final", "#include without the closing \""},
    {"comentário /* sem fechamento", "comment /* never closed"},
    {"string sem fechamento: falta o \" final", "string never closed: the final \" is missing"},
    {"sequência de escape desconhecida: \\%c", "unknown escape sequence: \\%c"},
    {"string longa demais (limite de %d bytes)", "string too long (limit of %d bytes)"},
    {"nome longo demais", "name too long"},
    {"número grande demais para um int de 32 bits", "number too large for a 32-bit int"},
    {"caractere desconhecido '%c'", "unknown character '%c'"},

    /* running */
    {"a saída passou de %d bytes", "the output went over %d bytes"},
    {"o programa passou de %d passos sem terminar (loop infinito?)", "the program went over %d steps without ending (endless loop?)"},
    {"a pilha de chamadas estourou: mais de %d chamadas aninhadas (recursão sem fim?)",
     "the call stack overflowed: more than %d nested calls (endless recursion?)"},
    {"a pilha de chamadas estourou: sem espaço para as variáveis de '%s'",
     "the call stack overflowed: no room for the variables of '%s'"},
    {"divisão por zero: o divisor é 0 neste ponto", "division by zero: the divisor is 0 here"},

    /* memory */
    {"acesso pelo endereço NULL: este ponteiro não aponta para nada", "access through the NULL address: this pointer points to nothing"},
    {"o endereço 0x%X não é de nenhuma variável nem bloco", "address 0x%X belongs to no variable or block"},
    {"este ponteiro guarda o endereço de uma variável que morreu quando a função dela terminou",
     "this pointer holds the address of a variable that died when its function ended"},
    {"o bloco da linha %d tem %d byte(s), menos que um int: faltou '* sizeof(int)' no malloc?",
     "the block from line %d has %d byte(s), less than an int: is '* sizeof(int)' missing in the malloc?"},
    {"acesso fora do limite: o bloco da linha %d tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
     "out of bounds: the block from line %d has %d element(s), indexes 0 to %d, and the index used was %lld"},
    {"acesso fora do limite: '%s' tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
     "out of bounds: '%s' has %d element(s), indexes 0 to %d, and the index used was %lld"},
    {"uso depois do free: o bloco da linha %d foi liberado na linha %d", "use after free: the block from line %d was freed on line %d"},
    {"leitura de lixo: '%s[%d]' ainda não recebeu nenhum valor", "garbage read: '%s[%d]' was never given a value"},
    {"leitura de lixo: o elemento %d do bloco da linha %d ainda não recebeu nenhum valor",
     "garbage read: element %d of the block from line %d was never given a value"},
    {"a distância entre ponteiros só existe dentro do mesmo vetor ou bloco",
     "the distance between pointers only exists inside the same array or block"},
    {"free de '%s', que é da pilha: só se libera o que veio do malloc", "free of '%s', which is on the stack: only what malloc gave can be freed"},
    {"free duas vezes: o bloco da linha %d já foi liberado na linha %d", "double free: the block from line %d was already freed on line %d"},
    {"free no meio do bloco da linha %d: passe o endereço que o malloc devolveu",
     "free in the middle of the block from line %d: pass the address malloc returned"},
    {"vazamento: o bloco de %d bytes alocado aqui nunca foi liberado", "leak: the block of %d bytes allocated here was never freed"},

    /* statements and declarations */
    {"a condição precisa de um valor, e isto é void", "the condition needs a value, and this is void"},
    {"o tamanho do vetor precisa ser um número, como em int v[8]", "the array's size must be a number, as in int v[8]"},
    {"um vetor da RatVM tem de 1 a %d elementos", "a RatVM array has 1 to %d elements"},
    {"'%s' tem %d elemento(s) e recebeu %d valores", "'%s' has %d element(s) and got %d values"},
    {"falta o tamanho de '%s': int %s[8]", "the size of '%s' is missing: int %s[8]"},
    {"uma variável é 'int', 'int *' ou 'int **', não '%s'", "a variable is 'int', 'int *' or 'int **', not '%s'"},
    {"esperado um nome de variável antes de '%s'", "expected a variable name before '%s'"},
    {"essa operação precisa de int, e recebeu '%s'", "this operation needs an int, and got '%s'"},
    {"um ponteiro só anda com += e -=", "a pointer only moves with += and -="},
    {"%s é um vetor: mude um elemento de cada vez, como em %s[0] = ...", "%s is an array: change one element at a time, as in %s[0] = ..."},
    {"expressão sem efeito: o resultado de '%s' nunca é usado", "expression without effect: the result of '%s' is never used"},
    {"expressão sem efeito: o valor lido nunca é usado", "expression without effect: the value read is never used"},
    {"só '*p', 'v[i]' ou uma variável podem mudar de valor aqui", "only '*p', 'v[i]' or a variable can change value here"},
    {"'=' guarda um valor; para comparar, use '=='", "'=' stores a value; to compare, use '=='"},
    {"esperava uma atribuição antes de '%s'", "expected an assignment before '%s'"},
    {"bloco sem fechamento: falta '}'", "block never closed: '}' is missing"},
    {"%%d mostra um int, e o argumento é '%s' (para um endereço, use %%p)", "%%d shows an int, and the argument is '%s' (for an address, use %%p)"},
    {"%%p mostra um endereço, e o argumento é '%s'", "%%p shows an address, and the argument is '%s'"},
    {"especificador de formato não suportado: '%%%c' (a RatVM conhece %%d, %%p e %%%%)",
     "unsupported format specifier: '%%%c' (the RatVM knows %%d, %%p and %%%%)"},
    {"printf espera um texto entre aspas como primeiro argumento", "printf expects a quoted text as its first argument"},
    {"printf tem %d especificador(es) %%d e %d argumento(s)", "printf has %d %%d specifier(s) and %d argument(s)"},
    {"puts espera um texto entre aspas", "puts expects a quoted text"},
    {"esperado '%s' antes de '%s'", "expected '%s' before '%s'"},
    {"'%s' só existe dentro de um laço", "'%s' only exists inside a loop"},
    {"a RatVM ainda não conhece '%s': use if/else ou um laço", "the RatVM does not know '%s' yet: use if/else or a loop"},
    {"'return' com valor numa função void", "'return' with a value in a void function"},
    {"tipo desconhecido '%s': a RatVM conhece só int", "unknown type '%s': the RatVM only knows int"},
    {"o endereço que '%s' devolveu se perdeu: guarde num ponteiro", "the address '%s' returned was lost: keep it in a pointer"},
    {"instrução não reconhecida antes de '%s'", "unrecognized statement before '%s'"},
    {"parâmetros são 'int nome' (encontrei '%s')", "parameters are 'int name' (found '%s')"},
    {"esperado o nome do parâmetro antes de '%s'", "expected the parameter's name before '%s'"},
    {"parâmetros demais (limite de %d)", "too many parameters (limit of %d)"},
    {"esperava uma função, como 'int main(void) { ... }', antes de '%s'", "expected a function, like 'int main(void) { ... }', before '%s'"},
    {"esperado o nome da função antes de '%s'", "expected the function's name before '%s'"},
    {"variáveis globais ainda não existem na RatVM: declare '%s' dentro de uma função",
     "global variables do not exist in the RatVM yet: declare '%s' inside a function"},
    {"o programa precisa começar com 'int main(void)': main devolve int", "the program must start with 'int main(void)': main returns int"},
    {"o programa precisa começar com 'int main(void)'", "the program must start with 'int main(void)'"},
    {"'%s' já é uma função da API e não pode ser redefinida", "'%s' is already an API function and cannot be redefined"},
    {"tipos conflitantes para '%s' (declarada antes em %s:%d)", "conflicting types for '%s' (declared before at %s:%d)"},
    {"funções demais (limite de %d)", "too many functions (limit of %d)"},
    {"múltipla definição de '%s'; a primeira está em %s:%d", "multiple definition of '%s'; the first is at %s:%d"},
    {"referência indefinida para '%s' (declarada, mas nenhum arquivo a define)", "undefined reference to '%s' (declared, but no file defines it)"},
    {"referência indefinida para '%s'", "undefined reference to '%s'"},
    {"'%s' foi declarada e nunca lida", "'%s' was declared and never read"},
    {"redeclaração de '%s' no mesmo escopo", "'%s' declared again in the same scope"},
    {"variáveis demais numa função (limite de %d)", "too many variables in a function (limit of %d)"},
    {"as variáveis desta função não cabem na pilha (limite de %d bytes)", "this function's variables do not fit on the stack (limit of %d bytes)"},
    {"programa grande demais para a RatVM (limite de %d construções)", "program too large for the RatVM (limit of %d constructs)"},
    {"arquivos demais no projeto (limite de %d)", "too many files in the project (limit of %d)"},
    {"o programa foi recompilado ou não compilou", "the program was rebuilt or did not compile"},
    {"'%s' precisa receber %d argumento(s), mas o jogo chama com %d", "'%s' must take %d argument(s), but the game calls it with %d"},

    /* from the game: missions and the Arena's API */
    {"ler(): não há mais leituras (esta rodada tinha %d)", "ler(): there are no more readings (this run had %d)"},
    {"%s(%d): o mural da colônia tem %d posições, de 0 a %d", "%s(%d): the colony's board has %d slots, from 0 to %d"},
    {"%s(%d): a memória do rato tem %d posições, de 0 a %d", "%s(%d): the rat's memory has %d places, from 0 to %d"},
    {"arquivos de código demais no projeto: a RatVM compila até 32", "too many source files in the project: the RatVM compiles up to 32"},
    {"o projeto é grande demais para compilar", "the project is too large to compile"},
    {"falta 'void on_turn_started(void)': é a função que o jogo chama para cada rato a cada turno",
     "'void on_turn_started(void)' is missing: the game calls it for each rat on each turn"},
};

const VmMessage *vm_messages(int *count)
{
    *count = (int)(sizeof table / sizeof table[0]);
    return table;
}

const char *vm_text(const char *pt)
{
    if (i18n_lang() != LANG_EN) {
        return pt;
    }
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) {
        if (strcmp(table[i][0], pt) == 0) {
            return table[i][1];
        }
    }
    return pt;
}
