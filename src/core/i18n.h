#ifndef RATOS_I18N_H
#define RATOS_I18N_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    LANG_PT,
    LANG_EN,
    LANG_COUNT
} Lang;

/* Every player-facing string, with Portuguese and English side by side so
 * a missing translation is visible in review. X(id, pt, en) */
#define RATOS_STRINGS(X) \
    X(S_BIOS_TITLE, "RATOS BIOS v0.87   (c) 1987 Colônia Unida dos Roedores", \
                    "RATOS BIOS v0.87   (c) 1987 United Rodent Colony") \
    X(S_BIOS_CPU, "Processador: R-8088 a 4,77 MHz, refrigerado por ventilador e esperança", \
                  "Processor: R-8088 at 4.77 MHz, cooled by a fan and hope") \
    X(S_MEMTEST, "Teste de memória:", "Memory test:") \
    X(S_DEV_KEYBOARD, "Controlador de teclado", "Keyboard controller") \
    X(S_DEV_MONITOR, "Monitor de fósforo verde P1", "P1 green phosphor monitor") \
    X(S_DEV_TAPE, "Unidade de fita 0 (arquivo morto)", "Tape drive 0 (dead archive)") \
    X(S_DEV_TAPE_NOTE, "sem resposta", "no response") \
    X(S_DEV_SECTOR7, "Setor 7 da memória", "Memory sector 7") \
    X(S_DEV_SECTOR7_NOTE, "endereços apontam para lugar nenhum", "addresses point nowhere") \
    X(S_DEV_COLONY, "Colônia de operadores", "Operator colony") \
    X(S_DEV_COLONY_NOTE, "312 ratos ativos", "312 rats active") \
    X(S_STATUS_OK, "[  OK  ]", "[  OK  ]") \
    X(S_STATUS_WARN, "[ ???? ]", "[ ???? ]") \
    X(S_STATUS_FAIL, "[FALHA ]", "[ FAIL ]") \
    X(S_LOADING_KERNEL, "Carregando RATOS.SYS", "Loading RATOS.SYS") \
    X(S_TAGLINE, "Todo byte tem uma história. Todo ponteiro leva a algum lugar.", \
                 "Every byte has a story. Every pointer leads somewhere.") \
    X(S_SUBTAGLINE, "Uma máquina obsoleta. Um sistema impossível. Uma colônia de ratos mantendo tudo vivo.", \
                    "An obsolete machine. An impossible operating system. A colony of rats keeping it alive.") \
    X(S_SKIP_HINT, "qualquer tecla acelera", "any key speeds up") \
    X(S_WIN_TERMINAL, "TERMINAL", "TERMINAL") \
    X(S_WIN_MEMORY, "MEMÓRIA · SETOR 7", "MEMORY · SECTOR 7") \
    X(S_WIN_CORRIDOR, "CORREDOR DE DADOS", "DATA CORRIDOR") \
    X(S_WIN_STUDIO, "RATSTUDIO", "RATSTUDIO") \
    X(S_WIN_EDITOR, "RatVM · C17 parcial · %s", "RatVM · C17 subset · %s") \
    X(S_WIN_MISSION, "MISSÃO", "MISSION") \
    X(S_WIN_OUTPUT, "SAÍDA", "OUTPUT") \
    X(S_STUDIO_ACT, "Ato %d · %s · etapa %d/%d", "Act %d · %s · stage %d/%d") \
    X(S_STUDIO_IDEA, "Ideia nova: %s", "New idea: %s") \
    X(S_STUDIO_HINT, "Dica: %s", "Hint: %s") \
    X(S_MI_PAPER, "No papel: %s", "On paper: %s") \
    X(S_FOCUS_HELP, "F10 sai do foco  F5 rodar  Alt+Shift+F arrumar  Ctrl+K comentar  Ctrl+Z desfazer  F9 manual", \
                    "F10 leaves focus  F5 run  Alt+Shift+F tidy  Ctrl+K comment  Ctrl+Z undo  F9 handbook") \
    X(S_WIN_LESSON, "R-07 EXPLICA", "R-07 EXPLAINS") \
    X(S_LS_IDEA, "A IDEIA", "THE IDEA") \
    X(S_LS_TRY_T, "PARA COMEÇAR", "TO START") \
    X(S_LS_TRY, "Rode com F5 mesmo sem terminar. Se der errado, esta página mostra a conta da entrada que falhou.", \
                "Run it with F5 even before finishing. If it fails, this page works out the input that failed.") \
    X(S_LS_PAPER, "A CONTA, NO PAPEL", "THE ANSWER, ON PAPER") \
    X(S_LS_STORY, "NO SEU PROGRAMA", "IN YOUR PROGRAM") \
    X(S_LS_THINK, "PERGUNTE-SE", "ASK YOURSELF") \
    X(S_LS_WHAT, "O QUE ACONTECEU", "WHAT HAPPENED") \
    X(S_LS_REMEMBER, "LEMBRE", "REMEMBER") \
    X(S_LS_WHY, "POR QUE FUNCIONA", "WHY IT WORKS") \
    X(S_LS_NO_LOOP, "Sem laço: aqui uma função chama a si mesma, com um problema menor a cada vez. O caso que para é o começo, e cada volta junta um valor ao que já estava certo.", \
                    "No loop: here a function calls itself, with a smaller problem each time. The case that stops is the start, and each return adds one value to what was already right.") \
    X(S_LS_COST, "Casos certos: %d. Custo: uns %d passos por caso; dá para chegar perto de %d.", \
                    "Cases right: %d. Cost: about %d steps per case; close to %d is possible.") \
    X(S_LS_COST_GOOD, "Casos certos: %d. Custo: uns %d passos por caso, dentro da meta de %d.", \
                         "Cases right: %d. Cost: about %d steps per case, within the goal of %d.") \
    X(S_LS_OTHER, "OUTRO CAMINHO", "ANOTHER WAY") \
    X(S_LS_KEY_IDEA, "Ctrl+E explica a ideia", "Ctrl+E explains the idea") \
    X(S_LS_KEY_PAPER, "Ctrl+E explica este caso", "Ctrl+E explains this case") \
    X(S_LS_KEY_WHY, "Ctrl+E mostra por que funciona", "Ctrl+E shows why it works") \
    X(S_STUDIO_WARNINGS, "AVISOS", "WARNINGS") \
    X(S_STUDIO_MORE_WARNINGS, "e mais %d aviso(s)", "and %d more warning(s)") \
    X(S_STUDIO_OPENED, "Missão %d: %s", "Mission %d: %s") \
    X(S_MI_CALL, "Em %s: ", "On %s: ") \
    X(S_MI_INPUTS, "Com as leituras %s: ", "With the readings %s: ") \
    X(S_MI_WRONG_VALUES, "%slinha %d: esperava \"%s\", saiu \"%s\".", "%sline %d: expected \"%s\", got \"%s\".") \
    X(S_MI_WRONG_TEXT, "%slinha %d: os números estão certos, mas o texto não. Esperava \"%s\", saiu \"%s\".", \
                       "%sline %d: the numbers are right, the text is not. Expected \"%s\", got \"%s\".") \
    X(S_MI_WRONG_SPACES, "%slinha %d: só faltam ou sobram espaços ou quebras de linha (\\n). Esperava \"%s\", saiu \"%s\".", \
                         "%sline %d: only spaces or line breaks (\\n) are missing or extra. Expected \"%s\", got \"%s\".") \
    X(S_MI_NOTHING, "(nada)", "(nothing)") \
    X(S_MI_FIX, "Corrija o erro e rode de novo.", "Fix the error and run again.") \
    X(S_MI_NEED_VARIABLE, "A saída está certa, mas o número foi escrito pronto. Guarde a conta numa variável e mostre-a com %d.", \
                          "The output is right, but the number was typed in. Keep the calculation in a variable and show it with %d.") \
    X(S_MI_NEED_HEADER, "A saída está certa. Falta o que esta missão treina: trazer as declarações com #include \"sensores.h\".", \
                        "The output is right. What this mission trains is missing: bring the declarations with #include \"sensores.h\".") \
    X(S_MI_NEED_HEAP, "A saída está certa. Falta o que esta missão treina: pedir a memória com malloc ou calloc.", \
                      "The output is right. What this mission trains is missing: ask for the memory with malloc or calloc.") \
    X(S_MS_SYNTAX, "SINTAXE", "SYNTAX") \
    X(S_MS_LOGIC, "LÓGICA", "LOGIC") \
    X(S_MS_FORMAT, "FORMATAÇÃO", "FORMATTING") \
    X(S_MS_MEMORY, "MEMÓRIA", "MEMORY") \
    X(S_MS_ENDLESS, "LAÇO SEM FIM", "ENDLESS LOOP") \
    X(S_MS_RUNTIME, "PAROU NO MEIO", "STOPPED MIDWAY") \
    X(S_MS_GOAL, "OBJETIVO DA MISSÃO", "MISSION GOAL") \
    X(S_MS_CASE, "%s · caso %d de %d", "%s · case %d of %d") \
    X(S_DF_WANT, "esperado", "expected") \
    X(S_DF_GOT, "saiu", "got") \
    X(S_DF_LINE, "Linha %d da saída:", "Output line %d:") \
    X(S_DF_NO_LINE, "(nada: falta esta linha)", "(nothing: this line is missing)") \
    X(S_DF_EXTRA_LINE, "(nada: esta linha sobra)", "(nothing: this line is extra)") \
    X(S_DF_SPACES, "Só espaços ou quebras de linha (\\n) diferem. · é um espaço.", "Only spaces or line breaks (\\n) differ. · is a space.") \
    X(S_DF_TEXT, "Os números estão certos; o texto em volta, não.", "The numbers are right; the words around them are not.") \
    X(S_ASK, "Pergunte-se: %s", "Ask yourself: %s") \
    X(S_ASK_SYNTAX, "o que falta na linha marcada, ou no fim da linha de cima? Costuma ser ; ) ou }.", \
                    "what is missing on the marked line, or at the end of the one above? Often ; ) or }.") \
    X(S_ASK_LOGIC, "fazendo a conta no papel com essas leituras, em que linha o seu valor se separa do esperado?", \
                   "working it out on paper with these readings, at which line does your value part from the expected one?") \
    X(S_ASK_FORMAT, "letra por letra, o que muda entre o pedido e o que saiu?", "letter by letter, what changes between the request and the output?") \
    X(S_ASK_MEMORY, "de quem é o endereço usado nessa linha? F7 volta até o passo em que ele foi guardado.", \
                    "who owns the address used on that line? F7 goes back to the step where it was stored.") \
    X(S_ASK_ENDLESS, "que variável da condição muda a cada volta? Se nenhuma muda, o laço não termina.", \
                     "which variable in the condition changes on each turn? If none does, the loop never ends.") \
    X(S_ASK_RUNTIME, "quantas vezes ler() é chamada? Algum divisor pode valer 0?", "how many times is ler() called? Can any divisor be 0?") \
    X(S_MI_ROOM, "Está certo. Há programas com uns %d passos: gastar menos rende mais na fazenda.", \
                 "It is right. Some programs take about %d steps: spending less makes the farm yield more.") \
    X(S_MI_PEAK, "Pico de heap: %d bytes.", "Peak heap: %d bytes.") \
    X(S_MI_PASSED, "Passou em %d caso(s), com %d passos em média.", "Passed %d case(s), %d steps on average.") \
    X(S_CONCEPT_VARIABLES, "variáveis", "variables") \
    X(S_CONCEPT_CONDITIONS, "condições", "conditions") \
    X(S_CONCEPT_LOOPS, "repetição", "loops") \
    X(S_CONCEPT_FUNCTIONS, "funções", "functions") \
    X(S_CONCEPT_ARRAYS, "vetores", "arrays") \
    X(S_CONCEPT_POINTERS, "ponteiros", "pointers") \
    X(S_CONCEPT_HEAP, "heap", "heap") \
    X(S_CONCEPT_STRUCTURES, "estruturas", "structures") \
    X(S_CONCEPT_ALGORITHMS, "algoritmos", "algorithms") \
    X(S_WIN_CAMPAIGN, "TRILHA", "TRAIL") \
    X(S_WIN_BRAIN, "RATBRAIN", "RATBRAIN") \
    X(S_BR_NEXT, "Siga com \"%s\". Ideia nova: %s.", "Go on with \"%s\". New idea: %s.") \
    X(S_BR_FIELD, "Hora de usar isso na Arena: \"%s\" (%s).", "Time to use it in the Arena: \"%s\" (%s).") \
    X(S_BR_STAGES, "%d de %d etapas", "%d of %d stages") \
    X(S_BR_REVIEW, "\"%s\" está dura. Refaça \"%s\" de outro jeito: ela treina %s, que esta missão usa.", \
                   "\"%s\" is tough. Redo \"%s\" in another way: it trains %s, which this mission uses.") \
    X(S_BR_DONE, "Trilha completa. Cada missão ainda aceita um programa mais curto em passos, e cada campo, menos turnos.", \
                 "Trail complete. Each mission still takes a program with fewer steps, and each field, fewer turns.") \
    X(S_BR_HABIT, "Seu erro mais comum", "Your most common mistake") \
    X(S_HABIT_SYNTAX, "sintaxe: leia o primeiro erro; os outros costumam vir dele.", "syntax: read the first error; the others often come from it.") \
    X(S_HABIT_OUTPUT, "saída diferente: teste à mão o caso que o retorno mostra.", "different output: work out by hand the case the feedback shows.") \
    X(S_HABIT_LOOP, "laço sem fim: confira o que muda a cada volta.", "endless loop: check what changes on each turn.") \
    X(S_HABIT_MEMORY, "memória: F7 mostra para onde cada endereço aponta.", "memory: F7 shows where each address points.") \
    X(S_HABIT_FORMAT, "formatação: compare a saída com o pedido, letra por letra.", "formatting: compare the output with the request, letter by letter.") \
    X(S_HABIT_RUNTIME, "parou no meio: divisão por zero ou leitura a mais.", "stopped midway: division by zero or one reading too many.") \
    X(S_WIN_MEMVIEW, "VISÃO DE MEMÓRIA", "MEMORY VISION") \
    X(S_MV_SAMPLE, "Amostra · passo %d · linha %d", "Sample · step %d · line %d") \
    X(S_MV_STEP, "Passo %d/%d · linha %d", "Step %d/%d · line %d") \
    X(S_MV_END, "Fim da execução · linha %d", "End of the run · line %d") \
    X(S_MV_STACK, "Pilha de chamadas:", "Call stack:") \
    X(S_MV_RANGE, "Índices válidos de 0 a %d", "Valid indices from 0 to %d") \
    X(S_MV_UNSET, "sem valor", "unwritten") \
    X(S_MV_OUTSIDE, "fora do limite", "out of bounds") \
    X(S_MV_HEAP, "HEAP", "HEAP") \
    X(S_MV_FREED, "liberado", "freed") \
    X(S_MV_LOST, "(sem dono)", "(no owner)") \
    X(S_MV_EMPTY, "Marque uma linha com Ctrl+B. F5 testa o programa e mostra a primeira parada gravada. Ctrl+J avança entre paradas. PgUp e PgDn mostram cada passo, com variáveis e endereços.", \
                  "Mark a line with Ctrl+B. F5 tests the program and shows the first recorded breakpoint. Ctrl+J moves between stops. PgUp and PgDn show each step with variables and addresses.") \
    X(S_MV_INPUTS, "Leituras: %s", "Readings: %s") \
    X(S_FAULT_NULL, "NULL é o endereço de lugar nenhum. Antes de usar *p, teste se p não é NULL.", \
                    "NULL is the address of nowhere. Before using *p, check that p is not NULL.") \
    X(S_FAULT_OUT_OF_BOUNDS, "Um vetor de n elementos vai de 0 a n - 1. Em C, passar disso pega a memória do vizinho sem avisar.", \
                             "An array of n elements goes from 0 to n - 1. In C, going past it touches the neighbor's memory without a word.") \
    X(S_FAULT_DEAD_FRAME, "As variáveis de uma função somem quando ela termina. O endereço sobrou, mas não há mais ninguém lá.", \
                          "A function's variables vanish when it ends. The address remained, but nobody lives there anymore.") \
    X(S_FAULT_FREED, "Depois do free, o bloco não é mais seu. Guarde o que precisa antes, e ponha o ponteiro em NULL.", \
                     "After free, the block is no longer yours. Keep what you need first, and set the pointer to NULL.") \
    X(S_FAULT_DOUBLE_FREE, "Cada malloc aceita um free só. Pôr o ponteiro em NULL depois do free evita o segundo.", \
                           "Each malloc takes only one free. Setting the pointer to NULL after free avoids the second.") \
    X(S_FAULT_BAD_FREE, "free só recebe o endereço exato que o malloc devolveu.", "free only takes the exact address malloc returned.") \
    X(S_FAULT_UNWRITTEN, "A memória nova vem com lixo. Escreva em cada posição antes de ler.", \
                         "New memory comes with garbage. Write each position before reading it.") \
    X(S_FAULT_WILD, "Este endereço não pertence a nada do programa.", "This address belongs to nothing in the program.") \
    X(S_FAULT_LEAK, "Ninguém devolveu este bloco. Num programa que roda sempre, a memória acaba.", \
                    "Nobody gave this block back. In a program that runs forever, memory runs out.") \
    X(S_STUDIO_SAVED, "Salvo em %s.", "Saved to %s.") \
    X(S_STUDIO_SAVE_FAIL, "Não consegui salvar o arquivo.", "Could not save the file.") \
    X(S_STUDIO_FAIL, "Ainda não. Veja o retorno ao lado.", "Not yet. See the feedback on the side.") \
    X(S_FARM_LINE, "Fazenda: %d un. · %d/min", "Farm: %d units · %d/min") \
    X(S_FARM_IDLE, "Enquanto você estava fora, a fazenda produziu %d unidades.", "While you were away, the farm produced %d units.") \
    X(S_MEM_NONE, "(nenhuma variável viva)", "(no live variables)") \
    X(S_MEM_EMPTY, "Memória: F5 roda e PgUp/PgDn anda", "Memory: F5 runs, PgUp/PgDn steps") \
    X(S_HELP_7, "  estudio  abre a RatStudio: editor e campanha", \
                "  studio   opens RatStudio: editor and campaign") \
    X(S_HELP_EXPLAIN, "  explain  o cartão de uma função: explain share()", \
                      "  explain  the card of a function: explain share()") \
    X(S_TERM_EXPLAIN_USE, "Use: explain share() ou inspect shared()", "Use: explain share() or inspect shared()") \
    X(S_TERM_NO_WORD, "Não conheço essa palavra. Tente explain move() ou explain shared().", \
                      "I do not know that word. Try explain move() or explain shared().") \
    X(S_TERM_WELCOME1, "RatOS 0.1 · terminal do operador", "RatOS 0.1 · operator terminal") \
    X(S_TERM_WELCOME2, "Digite 'ajuda' para ver os comandos.", "Type 'help' to see the commands.") \
    X(S_HELP_LEARN, "[Aprender e jogar]", "[Learn and play]") \
    X(S_HELP_PROJECT, "[Projeto]", "[Project]") \
    X(S_HELP_SYSTEM, "[Sistema]", "[System]") \
    X(S_HELP_KEYS, "[Teclas]", "[Keys]") \
    X(S_HELP_SCROLL, "PgUp/PgDn, Alt+←→ ou roda rolam. Ctrl+End: fim.", \
                     "PgUp/PgDn, Alt+←→ or wheel scroll. Ctrl+End: latest.") \
    X(S_HELP_1, "  ajuda    mostra esta lista", "  help     shows this list") \
    X(S_HELP_2, "  limpar   limpa o terminal", "  clear    clears the terminal") \
    X(S_HELP_3, "  idioma   alterna português e inglês", "  lang     switches Portuguese and English") \
    X(S_HELP_4, "  crt      liga ou desliga o efeito CRT", "  crt      turns the CRT effect on or off") \
    X(S_HELP_5, "  boot     reinicia a máquina", "  boot     restarts the machine") \
    X(S_TERM_UNKNOWN, "comando desconhecido: ", "unknown command: ") \
    X(S_TERM_ABOUT, "RatOS: aprenda C dentro de uma máquina habitada por ratos.", \
                    "RatOS: learn C inside a machine inhabited by rats.") \
    X(S_TERM_ABOUT_VM, "Nota honesta: a RatVM executa um subconjunto didático de C17 (não é GCC 1:1); há muitos caminhos e trade-offs válidos — veja 'guias' e F9!", \
                       "Honest note: RatVM runs an educational C17 subset (not 1:1 GCC); many valid paths and trade-offs exist — see 'guides' and F9!") \
    X(S_TERM_CRT_ON, "Efeito CRT ligado.", "CRT effect on.") \
    X(S_TERM_CRT_OFF, "Efeito CRT desligado.", "CRT effect off.") \
    X(S_TERM_LANG, "Idioma: português.", "Language: English.") \
    X(S_MEM_LEGEND, "?? = endereço instável", "?? = unstable address") \
    X(S_MEM_READER, "R-07 está lendo", "R-07 is reading") \
    X(S_RAT_LINE1, "R-07: Squeak. Você é o novo operador? O setor 7 está desaparecendo.", \
                   "R-07: Squeak. Are you the new operator? Sector 7 is disappearing.") \
    X(S_RAT_LINE2, "R-07: Os endereços de lá apontam para lugar nenhum. Precisamos de alguém que fale C.", \
                   "R-07: Its addresses point nowhere. We need someone who speaks C.") \
    X(S_UNIT_RAT, "rato %d", "rat %d") \
    X(S_UNIT_BUG, "inseto %d", "bug %d") \
    X(S_UNIT_RIVAL, "rival %d", "rival %d") \
    X(S_EV_GAVE, "%s passou %d byte(s) para %s.", "%s handed %d byte(s) to %s.") \
    X(S_EV_BUILD_STARTED, "%s começou: %s, nível %d, em (%d,%d).", "%s started: %s, level %d, at (%d,%d).") \
    X(S_EV_BUILT, "%s terminou: %s, nível %d, em (%d,%d).", "%s finished: %s, level %d, at (%d,%d).") \
    X(S_EV_REPAIRED, "%s consertou %d em (%d,%d).", "%s mended %d at (%d,%d).") \
    X(S_EV_STRUCK, "%s bateu em (%d,%d): -%d.", "%s struck (%d,%d): -%d.") \
    X(S_EV_SHOT, "A torre acertou %s: -%d de vida.", "The tower hit %s: -%d health.") \
    X(S_EV_RUINED, "%s em (%d,%d) veio abaixo.", "%s at (%d,%d) came down.") \
    X(S_EV_RECRUITED, "%s chegou à colônia: %s.", "%s joined the colony: %s.") \
    X(S_EV_RESEARCHED, "Pesquisa pronta: %s.", "Research done: %s.") \
    X(S_EV_ORDER_REFUSED, "Pedido recusado (linha %d), %s: %s.", "Order refused (line %d), %s: %s.") \
    X(S_EV_HUNGRY, "Faltaram %d byte(s) para a manutenção: todos perderam 1 de vida.", \
                   "Upkeep was %d byte(s) short: everyone lost 1 health.") \
    X(S_EV_FAULT_STUN, "%s: o programa travou, e o rato perde também o próximo turno.", \
                       "%s: the program hung, and the rat loses the next turn too.") \
    X(S_EV_FAULT_CORRUPT, "%s escreveu fora dos limites: uma célula ao lado corrompeu.", \
                          "%s wrote out of bounds: a cell beside it got corrupted.") \
    X(S_EV_FAULT_DAMAGE, "%s usou memória já liberada: a instalação mais próxima sofreu.", \
                         "%s used freed memory: the nearest building took the damage.") \
    X(S_EV_FAULT_DEBT, "%s vazou %d bloco(s): a colônia tem menos passos para pensar.", \
                       "%s leaked %d block(s): the colony has fewer steps to think.") \
    X(S_EV_CORRUPTED, "A célula (%d,%d) corrompeu.", "Cell (%d,%d) got corrupted.") \
    X(S_EV_CLEANED, "%s limpou a célula (%d,%d).", "%s cleaned cell (%d,%d).") \
    X(S_EV_WON_RIVAL, "Sua colônia superou a rival: %d a %d. Vitória.", "Your colony beat the rival: %d to %d. Victory.") \
    X(S_EV_LOST_RIVAL, "A colônia rival levou a melhor: %d a %d.", "The rival colony came out ahead: %d to %d.") \
    X(S_EV_DRAW, "Empate: %d a %d.", "A draw: %d to %d.") \
    X(S_REF_CLASS, "esta classe de rato não faz isso", "this class of rat cannot do that") \
    X(S_REF_NO_WORKS, "essa ação não está disponível neste campo", "this action is unavailable on this field") \
    X(S_REF_POOR, "não há bytes guardados que cheguem", "there are not enough bytes in stock") \
    X(S_REF_OCCUPIED, "não dá para construir em (%d,%d)", "nothing can be built at (%d,%d)") \
    X(S_REF_MAX_LEVEL, "já está no nível máximo", "it is at the top level already") \
    X(S_REF_NOTHING_BROKEN, "não há o que consertar em (%d,%d)", "there is nothing to mend at (%d,%d)") \
    X(S_REF_NEEDS_BARRACKS, "soldado só sai de um quartel pronto", "soldiers need a finished barracks") \
    X(S_REF_NEEDS_LAB, "falta um laboratório pronto", "it takes a finished lab") \
    X(S_REF_CROWDED, "a colônia está cheia: fazendas sustentam mais ratos", "the colony is full: farms feed more rats") \
    X(S_REF_NO_ROOM, "não há célula livre ao lado", "there is no free cell beside it") \
    X(S_REF_KNOWN, "já foi pesquisado", "it is researched already") \
    X(S_REF_STUNNED, "o programa travou no turno passado", "the program hung last turn") \
    X(S_REF_BAD_KIND, "isso não existe na lista", "there is no such thing on the list") \
    X(S_KIND_NEST, "ninho", "nest") \
    X(S_KIND_STORE, "armazém", "store") \
    X(S_KIND_FARM, "fazenda", "farm") \
    X(S_KIND_TOWER, "torre", "tower") \
    X(S_KIND_BARRACKS, "quartel", "barracks") \
    X(S_KIND_LAB, "laboratório", "lab") \
    X(S_KIND_RADAR, "radar", "radar") \
    X(S_KIND_FENCE, "cerca", "fence") \
    X(S_LV_NO_SAVE, "(nenhum jogo aberto)", "(no game open)") \
    X(S_LV_NOTE, "Vale para o jogo aberto: quanto o rival erra nas batalhas e quanto R-07 ajuda no RatStudio.", \
                 "For the open game: how much the rival slips in battles and how much R-07 helps in RatStudio.") \
    X(S_BT_PACE, "Rodadas", "Rounds") \
    X(S_BT_PACE_STILL, "nenhuma: o mapa não muda", "none: the map stays put") \
    X(S_BT_PACE_CALM, "longas", "long") \
    X(S_BT_PACE_NORMAL, "normais", "normal") \
    X(S_BT_PACE_WILD, "curtas", "short") \
    X(S_BT_NOTE_PACE, "A cada rodada, um evento muda o mapa dos dois lados. Rodadas curtas " \
                      "pedem um programa que se adapta sozinho.", \
                      "Each round, an event changes the map on both sides. Short rounds " \
                      "ask for a program that adapts by itself.") \
    X(S_RD_TITLE, "RODADA %d · %s · %d turnos", "ROUND %d · %s · %d turns") \
    X(S_RD_SMALL_TITLE, "RODADA %d", "ROUND %d") \
    X(S_RD_SMALL_LEFT, "vira em %d · carga %d", "turns in %d · charge %d") \
    X(S_RD_SMALL, "%s · vira em %d", "%s · turns in %d") \
    X(S_RD_LINE, "Rodada %d: %s · vira em %d · carga %d", "Round %d: %s · turns in %d · charge %d") \
    X(S_RD_LINE_STILL, "Sem rodadas · carga %d", "No rounds · charge %d") \
    X(S_RD_TOLD, "Rodada %d: %s. Hora de reler o seu código: F2.", "Round %d: %s. Time to reread your code: F2.") \
    X(S_RD_TOLD_HIT, "Rodada %d: %s. O seu código sente: %s, em %s:%d. F6 leva até lá.", \
                     "Round %d: %s. Your code feels it: %s, at %s:%d. F6 goes there.") \
    X(S_RD_NO_ADVICE, "Um purista lê o mapa.", "A purist reads the map.") \
    X(S_RD_HIT, "No seu código: %s, em %s:%d.", "In your code: %s, at %s:%d.") \
    X(S_RD_HITS, "No seu código: %s, em %s:%d, e em mais %d linha(s).", "In your code: %s, at %s:%d, and %d more line(s).") \
    X(S_RD_NEXT, "Depois vem: %s.", "Next comes: %s.") \
    X(S_RD_CHARGE, "Carga %d:", "Charge %d:") \
    X(S_RD_WHAT_NOW, "F2 reescreve o código · F4 lista eventos e feitiços · Espaço segue", \
                     "F2 rewrites the code · F4 lists events and spells · Space goes on") \
    X(S_RD_THOUGHT, "Pensar: %d passos por rato. Abaixo de %d, 1 de carga a cada 8 turnos; abaixo de %d, 2.", \
                    "Thinking: %d steps per rat. Under %d, 1 charge every 8 turns; under %d, 2.") \
    X(S_RI_CALM, "Ideia: uma fila de ordens no mural. Quem estiver livre tira a próxima.", \
                 "Idea: a queue of orders on the board. Whoever is free takes the next.") \
    X(S_RI_CAVE_IN, "Ideia: uma fila faz a busca em largura, que acha o caminho novo em volta das paredes.", \
                    "Idea: a queue does breadth-first search, which finds the new way around the walls.") \
    X(S_RI_OPENING, "Ideia: o caminho guardado pode não ser mais o menor. Refaça a busca, com uma fila.", \
                    "Idea: the path you kept may not be the shortest now. Search again, with a queue.") \
    X(S_RI_FEAST, "Ideia: um heap entrega sempre o depósito mais perto, sem ordenar todos.", \
                  "Idea: a heap always hands over the nearest deposit, without sorting them all.") \
    X(S_RI_DROUGHT, "Ideia: uma lista no mural com os depósitos que ainda têm bytes; tire os que acabam.", \
                    "Idea: a list on the board of the deposits that still have bytes; take out the empty ones.") \
    X(S_RI_BLACKOUT, "Ideia: uma tabela no mural. Perguntar a ela custa pouco; varrer o mapa não cabe no turno.", \
                     "Idea: a hash table on the board. Asking it is cheap; scanning the map does not fit in the turn.") \
    X(S_RI_JAMMING, "Ideia: route() é uma busca com fila. Sem ela, escreva a sua.", \
                    "Idea: route() is a search with a queue. Without it, write your own.") \
    X(S_RI_COLD, "Ideia: Strategy. Uma função para cada plano, e um só lugar que escolhe pelo event().", \
                 "Idea: Strategy. One function for each plan, and one place that chooses by event().") \
    X(S_RI_SWARM, "Ideia: Observer. on_enemy_detected escreve o alarme no mural, e os outros leem.", \
                  "Idea: Observer. on_enemy_detected writes the alarm on the board, and the others read it.") \
    X(S_RI_SALE, "Ideia: se as obras estão numa fila de ordens, ponha a da feira na frente.", \
                 "Idea: if the works are in a queue of orders, put the one on sale first.") \
    X(S_RP_REPERTOIRE, "Repertório", "Repertoire") \
    X(S_RP_TIP_REPERTOIRE, "A rival tentou mais coisas diferentes: cada novidade vale ponto e carga.", \
                           "The rival tried more different things: each new one gives a point and charge.") \
    X(S_LV_LABEL, "Dificuldade", "Difficulty") \
    X(S_LV_BEGINNER, "Iniciante", "Beginner") \
    X(S_LV_INTERMEDIATE, "Intermediário", "Intermediate") \
    X(S_LV_ADVANCED, "Avançado", "Advanced") \
    X(S_LV_PURIST, "Purista", "Purist") \
    X(S_LV_BEGINNER_IS, "O rival erra muito e o código dele às vezes não compila. Você começa com 8 bytes a mais (por isso não vale recorde) e sabe " \
                        "o que vem na próxima rodada. No RatStudio, as dicas chegam já nos primeiros erros.", \
                        "The rival slips a lot and its code sometimes does not build. You start 8 bytes ahead (so it sets no record) and know " \
                        "what the next round brings. In RatStudio, hints come with the first mistakes.") \
    X(S_LV_INTERMEDIATE_IS, "O rival ainda erra, mas menos. A previsão da próxima rodada pede um radar. No RatStudio, as dicas " \
                            "crescem conforme você insiste.", \
                            "The rival still slips, but less. Knowing the next round takes a radar. In RatStudio, hints grow " \
                            "as you insist.") \
    X(S_LV_ADVANCED_IS, "O rival quase não erra. A rodada não dá ideias de código, e no RatStudio R-07 só faz perguntas.", \
                        "The rival hardly slips. Rounds give no ideas for the code, and in RatStudio R-07 only asks questions.") \
    X(S_LV_PURIST_IS, "O rival nunca erra, só não vê o futuro. A rodada diz o nome do evento e mais nada. No RatStudio, só o " \
                      "caso em que o programa falhou.", \
                      "The rival never slips; it just cannot see the future. A round tells its name and nothing else. In " \
                      "RatStudio, only the case that failed.") \
    X(S_MAT_BYTES, "bytes", "bytes") \
    X(S_MAT_WOOD, "madeira", "wood") \
    X(S_MAT_STONE, "pedra", "stone") \
    X(S_MAT_SCRAP, "sucata", "scrap") \
    X(S_KIND_CLINIC, "clínica", "clinic") \
    X(S_KIND_KITCHEN, "cozinha", "kitchen") \
    X(S_KIND_WORKSHOP, "oficina", "workshop") \
    X(S_KIND_ARCHIVE, "arquivo", "archive") \
    X(S_KIND_MONUMENT, "monumento", "monument") \
    X(S_KIND_SLINGER, "atirador", "slinger") \
    X(S_KIND_MINER, "pedreiro", "miner") \
    X(S_TRAIT_SLINGER, "acerta a 3 casas, em linha", "hits 3 cells away, in line") \
    X(S_TRAIT_MINER, "cava em 1 turno, mais pedra", "digs in 1 turn, more stone") \
    X(S_ITEM_NONE, "nada", "nothing") \
    X(S_ITEM_BAG, "mochila", "bag") \
    X(S_ITEM_BLADE, "lâmina", "blade") \
    X(S_ITEM_ARMOR, "armadura", "armor") \
    X(S_ITEM_BOOTS, "botas", "boots") \
    X(S_ITEM_LAMP, "lanterna", "lamp") \
    X(S_ITEM_FAN, "ventoinha", "fan") \
    X(S_ITEM_FLASK, "cantil", "flask") \
    X(S_ITEM_NOTES, "caderno", "notebook") \
    X(S_TRAP_NONE, "nenhuma", "none") \
    X(S_TRAP_SPIKE, "espinho", "spike") \
    X(S_TRAP_GLUE, "cola", "glue") \
    X(S_TRAP_THIEF, "ladra", "thief") \
    X(S_TRAP_STEAM, "vapor", "steam") \
    X(S_TRAP_NOISE, "ruído", "noise") \
    X(S_TRAP_ROT, "podridão", "rot") \
    X(S_WH_TRAP, "Armadilha %s: %d de sucata. %s", "Trap %s: %d scrap. %s") \
    X(S_WT_SPIKE, "Fere quem pisa: 2 de vida.", "Hurts whoever steps on it: 2 health.") \
    X(S_WT_GLUE, "Prende quem pisa por 4 turnos.", "Holds whoever steps on it for 4 turns.") \
    X(S_WT_THIEF, "Leva a carga de quem pisa, para o ninho de quem a armou.", "Takes the load of whoever steps on it, to the nest of whoever set it.") \
    X(S_WT_STEAM, "Esquenta a cabeça: +60 de calor. Quem pensa muito perde o turno seguinte.", "Heats the head: +60 heat. Whoever thinks hard loses the next turn.") \
    X(S_WT_NOISE, "Por 10 turnos, o rato vê só ao lado, e nearest_x e route não respondem.", "For 10 turns the rat sees only beside it, and nearest_x and route do not answer.") \
    X(S_WT_ROT, "Corrompe as células em volta, menos a de onde o rato veio. Elas voltam em 12 turnos, ou antes com repair.", "Spoils the cells around it, but the one the rat came from. They come back in 12 turns, or sooner with repair.") \
    X(S_PILE_MIXED, "misturada", "mixed") \
    X(S_PILE_NEARLY, "quase em ordem", "nearly in order") \
    X(S_PILE_REVERSED, "ao contrário", "reversed") \
    X(S_PILE_FEW, "poucos tamanhos", "few sizes") \
    X(S_VO_NONE, "sem vocação", "no vocation") \
    X(S_VO_FORESTERS, "lenhadores", "foresters") \
    X(S_VO_MASONS, "pedreiros-livres", "masons") \
    X(S_VO_TINKERS, "sucateiros", "tinkers") \
    X(S_VO_SCHOLARS, "estudiosos", "scholars") \
    X(S_VO_RAIDERS, "saqueadores", "raiders") \
    X(S_VT_OF, "vocação: %s", "vocation: %s") \
    X(S_VT_NONE, "nem vantagem, nem custo: adopt() escolhe uma", "no edge and no cost: adopt() picks one") \
    X(S_VT_FORESTERS, "2 de madeira por vez; 1 pedra a menos por parede", "2 wood at a time; 1 stone less per wall") \
    X(S_VT_MASONS, "obras com 1/3 menos pedra e mais vida; ratos custam 1 a mais", "works take 1/3 less stone and stand longer; rats cost 1 more") \
    X(S_VT_TINKERS, "peças na metade do tempo, mais sucata; fazendas mais lentas", "crafts in half the time, more scrap; slower farms") \
    X(S_VT_SCHOLARS, "pesquisa por 3/4, 1/4 mais passos; soldados mordem 1 a menos", "research for 3/4, 1/4 more steps; fighters bite 1 less") \
    X(S_VT_RAIDERS, "soldados 2 bytes mais baratos, 3 bytes por abate; +1 de manutenção", "fighters 2 bytes cheaper, 3 bytes per kill; +1 upkeep") \
    X(S_WK_STORE, "drop() também entrega nele: o caminho encurta.", "drop() delivers to it too: shorter ways.") \
    X(S_WK_FARM, "1 byte a cada 6, 4 ou 3 turnos, conforme o nível; sustenta mais 3 ratos. Para na seca.", "1 byte every 6, 4 or 3 turns, by level; feeds 3 more rats. Stops in a drought.") \
    X(S_WK_TOWER, "Acerta o inimigo mais perto, a até 3 passos. Não sai do lugar.", "Hits the nearest enemy, up to 3 steps away. It stays where it is.") \
    X(S_WK_BARRACKS, "Permite recrutar soldados e atiradores, que saem dele.", "Allows soldiers and slingers, who leave from it.") \
    X(S_WK_LAB, "Permite research(). Sozinho não rende nada.", "Allows research(). By itself it yields nothing.") \
    X(S_WK_RADAR, "Enxerga 8 passos, mais 2 por nível, e prevê o próximo evento.", "Sees 8 steps, plus 2 per level, and foretells the next event.") \
    X(S_WK_FENCE, "Só atrapalha a passagem, dos dois lados.", "Only gets in the way, of both sides.") \
    X(S_WK_INN, "Descanso: devolve 12 de fôlego a quem para ao lado, cura devagar, abriga mais 2 ratos e segura o frio.", "Rest: gives 12 breath back to whoever stops beside it, heals slowly, shelters 2 more rats and holds the cold off.") \
    X(S_WK_PIPE, "Ligado ao ninho, drop() nele entrega na hora, menos 1. Um quebrado corta todos os de trás.", "Joined to the nest, drop() on it delivers at once, less 1. A broken one cuts off all behind it.") \
    X(S_WK_CLINIC, "Cura 1 por turno quem está ao lado e esfria a cabeça. Não descansa nem abriga ninguém.", "Heals 1 a turn whoever is beside it and cools the head. It gives no rest and no shelter.") \
    X(S_WK_KITCHEN, "Troca 1 byte por 20 de fôlego, sem parar o rato. Com o ninho vazio, não serve nada.", "Trades 1 byte for 20 breath, without stopping the rat. With an empty nest it serves nothing.") \
    X(S_WK_WORKSHOP, "Faz peças com craft(). Com on_craft, saem finas.", "Makes pieces with craft(). With on_craft, they come out fine.") \
    X(S_WK_ARCHIVE, "Mais 256 posições de mural, pedidas com grab() e devolvidas com release().", "256 more places on the board, asked for with grab() and given back with release().") \
    X(S_WK_MONUMENT, "De pé por 30 turnos, vence a batalha. Os dois lados veem onde está.", "Standing for 30 turns, it wins the battle. Both sides see where it is.") \
    X(S_WK_BAG, "Mais carga: 2 na comum, 4 a 6 na fina.", "More load: 2 if plain, 4 to 6 if fine.") \
    X(S_WK_BLADE, "Morde mais: 1 na comum, 2 a 4 na fina.", "Bites harder: 1 if plain, 2 to 4 if fine.") \
    X(S_WK_ARMOR, "Leva menos dano: 1 na comum, até 2 na fina.", "Takes less damage: 1 if plain, up to 2 if fine.") \
    X(S_WK_BOOTS, "Na comum, nenhuma carga pesa. Na fina, andar não gasta fôlego.", "If plain, no load is heavy. If fine, walking takes no breath.") \
    X(S_WK_FAN, "Esfria a cabeça de quem pensa muito: 8 a 30 de calor a menos por turno. Ocupa um lugar da carga.", \
      "Cools the head of a rat that thinks a lot: 8 to 30 less heat each turn. Takes one place of the load.") \
    X(S_WK_FLASK, "Mais fôlego: 15 a 50. Ocupa um lugar da carga.", "More breath: 15 to 50. Takes one place of the load.") \
    X(S_WK_NOTES, "Mais lugares para remember(): 4 a 16. Ocupa um lugar da carga.", "More places for remember(): 4 to 16. Takes one place of the load.") \
    X(S_WH_HYBRID, "%s por achado ou hybrid(CORRUPTOR) com FAST_CLOCK. %s", "%s from finds or hybrid(CORRUPTOR) with FAST_CLOCK. %s") \
    X(S_WH_FOUND, "%s: não se faz, só se acha. %s", "%s: never made, only found. %s") \
    X(S_WK_LAMP, "Enxerga mais longe: 2 na comum, 3 a 5 na fina.", "Sees farther: 2 if plain, 3 to 5 if fine.") \
    X(S_WK_MAP, "libera route()", "opens route()") \
    X(S_WK_CHEEKS, "2 a mais de carga para quem carrega", "2 more load for whoever carries") \
    X(S_WK_TEETH, "soldados e atiradores mordem 1 a mais", "soldiers and slingers bite 1 more") \
    X(S_WK_CLOCK, "50% mais passos para pensar", "50% more steps to think") \
    X(S_WH_CLASS, "%s: %s. Vida %d, carga %d, ataque %d, fôlego %d, vê %d. %s", "%s: %s. Health %d, load %d, attack %d, breath %d, sees %d. %s") \
    X(S_WH_CLASS_BASIC, "%s: %s. Vida %d, carga %d, ataque %d, fôlego %d, vê %d.", "%s: %s. Health %d, load %d, attack %d, breath %d, sees %d.") \
    X(S_WH_SPELL, "%s: custa %d de carga agora. O manual mostra o desenho de cada feitiço.", "%s: costs %d charge now. The handbook shows each spell's pattern.") \
    X(S_WH_SPELL_BASIC, "%s: um desenho de ratos parados; o manual mostra a forma.", "%s: a pattern of still rats; the handbook shows its shape.") \
    X(S_WH_TECH, "%s: %d bytes, com um LAB pronto. %s.", "%s: %d bytes, with a finished LAB. %s.") \
    X(S_WAY_WORTH, "pelo valor", "by worth") \
    X(S_WAY_FORCE, "pela força", "by force") \
    X(S_WAY_MONUMENT, "pelo monumento", "by the monument") \
    X(S_WAY_ECONOMY, "pela economia", "by economy") \
    X(S_WAY_TERRITORY, "pelo território", "by territory") \
    X(S_WAY_KNOWLEDGE, "pelo saber", "by knowledge") \
    X(S_REF_MIXED, "ele já carrega outro material: entregue antes", "it already carries another material: deliver first") \
    X(S_REF_TIRED, "sem fôlego: ele precisa de um turno parado", "out of breath: it needs a turn standing still") \
    X(S_REF_NEEDS_WORKSHOP, "falta uma oficina pronta", "it needs a finished workshop") \
    X(S_REF_BUSY, "ainda em uso ou em intervalo de espera", "still busy or on cooldown") \
    X(S_REF_NO_ITEM, "não há dessa peça no ninho", "there is none of that in the nest") \
    X(S_REF_LATE, "a vocação se escolhe uma vez só, nos primeiros 15 turnos", "a vocation is chosen only once, in the first 15 turns") \
    X(S_REF_ONLY_ONE, "um monumento por colônia", "one monument per colony") \
    X(S_REF_NOT_YOURS, "não há obra sua ali para desmontar", "there is nothing of yours there to take apart") \
    X(S_REF_LOCKED, "isso vem com um módulo que a colônia não pegou", "that comes with a module the colony did not take") \
    X(S_REF_NO_MARK, "não há marca para apertar ali", "there is no mark to press there") \
    X(S_REF_BARE, "ele não veste nada que possa entregar", "it wears nothing to hand over") \
    X(S_REF_NOBODY_THERE, "ali não há ninho, oficina nem um dos nossos", "there is no nest, workshop nor one of ours there") \
    X(S_REF_NO_TRAP, "a colônia não sabe de armadilha ali", "the colony knows of no trap there") \
    X(S_REF_INTERRUPTED, "ação interrompida por dano ou mudança de alvo", "damage or a changed target interrupted the action") \
    X(S_REF_WOOD, "falta 1 madeira para reparar", "repair needs 1 wood") \
    X(S_REF_STONE, "falta 1 pedra para reforçar", "reinforcement needs 1 stone") \
    X(S_REF_NEEDS_FULL, "termine a obra e repare até 100%", "finish construction and repair to 100%") \
    X(S_REF_REINFORCED, "reforço ainda ativo", "reinforcement still active") \
    X(S_EV_REINFORCED, "%s reforçou (%d,%d) em %d PV.", "%s reinforced (%d,%d) by %d HP.") \
    X(S_INTACT, "íntegra", "intact") \
    X(S_DAMAGED, "danificada", "damaged") \
    X(S_CRITICAL, "crítica", "critical") \
    X(S_BRACED, "reforçada", "braced") \
    X(S_REF_TRAPS_MAX, "a colônia já tem todas as armadilhas que pode", "the colony has as many traps set as it may") \
    X(S_EV_TRAP_SEEN, "Armadilha em (%d,%d): %s.", "Trap at (%d,%d): %s.") \
    X(S_EV_SPRUNG, "%s caiu numa armadilha: %s.", "%s set off a trap: %s.") \
    X(S_EV_SPRUNG_TOOK, "%s caiu numa armadilha: %s levou %d.", "%s set off a trap: %s took %d.") \
    X(S_EV_DISARMED, "%s desarmou: %s.", "%s disarmed: %s.") \
    X(S_EV_DISARM_SLIP, "%s desarmou do pior jeito: %s disparou nele.", "%s disarmed it the hard way: %s went off on it.") \
    X(S_EV_TRAP_SET, "%s armou: %s.", "%s set a trap: %s.") \
    X(S_EV_FIND, "Achado em (%d,%d): %s.", "Found at (%d,%d): %s.") \
    X(S_EV_TOOK, "%s pegou do chão: %s.", "%s picked up: %s.") \
    X(S_EV_HANDED, "%s entregou: %s.", "%s handed over: %s.") \
    X(S_EV_FELL, "Caiu em (%d,%d): %s.", "Fell at (%d,%d): %s.") \
    X(S_EV_MARK, "%s apertou a marca %d.", "%s pressed mark %d.") \
    X(S_EV_SLIP, "%s errou na marca %d: %s.", "%s got mark %d wrong: %s.") \
    X(S_EV_SOLVED, "%s resolveu a tarefa da rodada: +%d bytes e um selo.", "%s solved the round's task: +%d bytes and a seal.") \
    X(S_EV_TILE, "Uma telha acertou %s.", "A tile hit %s.") \
    X(S_SLIP_WANT, "essa marca não entra na regra", "that mark is not in the rule") \
    X(S_SLIP_FIRST, "havia outra antes dela", "another one came before it") \
    X(S_SLIP_TURN, "não era o turno", "it was not the turn") \
    X(S_SLIP_ALONE, "faltou gente nas outras marcas", "the other marks were empty") \
    X(S_SLIP_GOODS, "o material não é esse", "that is not the material") \
    X(S_MD_BYTES, "só bytes", "only bytes") \
    X(S_MD_SPELLS, "Feitiços", "Spells") \
    X(S_MD_SPELLS_IS, "Ratos parados em um desenho lançam um efeito: colheita em dobro, mordida maior, escudo.", "Rats standing in a pattern cast an effect: gather twice, bite harder, shield.") \
    X(S_MD_SPELLS_COSTS, "O desenho tira três ratos do trabalho, e cada lançamento encarece o próximo.", "The pattern takes three rats off work, and each cast makes the next dearer.") \
    X(S_MD_MONUMENT, "Monumento", "Monument") \
    X(S_MD_MONUMENT_IS, "Uma obra cara que vale 56 pontos se estiver de pé no fim.", "A dear work worth 56 points if it stands at the end.") \
    X(S_MD_MONUMENT_COSTS, "Come quase todo o material, e não produz nada até lá.", "It eats nearly all the material, and makes nothing until then.") \
    X(S_MD_WALLS, "Torres", "Towers") \
    X(S_MD_WALLS_IS, "Torres acertam sozinhas quem chega perto; cercas trancam o caminho.", "Towers hit whoever comes near by themselves; fences bar the way.") \
    X(S_MD_WALLS_COSTS, "Torre não colhe nem anda: contra quem não ataca, é peso.", "A tower neither gathers nor walks: useless if nobody attacks.") \
    X(S_MD_BARRACKS, "Quartel", "Barracks") \
    X(S_MD_BARRACKS_IS, "Soldados e fundeiros, para defender ou para atacar o outro ninho.", "Soldiers and slingers, to defend or to attack the other nest.") \
    X(S_MD_BARRACKS_COSTS, "Quem luta não colhe, e come igual.", "Who fights does not gather, and eats the same.") \
    X(S_MD_WORKSHOP, "Oficina", "Workshop") \
    X(S_MD_WORKSHOP_IS, "Peças para vestir: carregar mais, cansar menos, ver longe. Com as partes ordenadas, saem finas.", "Things to wear: carry more, tire less, see farther. With their parts sorted, they come out fine.") \
    X(S_MD_WORKSHOP_COSTS, "Gasta madeira e sucata, e ordenar mal gasta turnos.", "It spends wood and scrap, and sorting badly spends turns.") \
    X(S_MD_INNS, "Estalagens", "Inns") \
    X(S_MD_INNS_IS, "Lugar para mais ratos, e para descansar, comer e curar.", "Room for more rats, and to rest, eat and heal.") \
    X(S_MD_INNS_COSTS, "Rato parado na porta descansa, mas não trabalha.", "A rat at the door rests, but does not work.") \
    X(S_MD_LIBRARY, "Biblioteca", "Library") \
    X(S_MD_LIBRARY_IS, "Um laboratório que melhora todos os ratos de uma vez, e um arquivo com grab e release.", "A lab that improves every rat at once, and an archive with grab and release.") \
    X(S_MD_LIBRARY_COSTS, "Demora a se pagar: quanto mais tarde, pior o negócio.", "It takes long to pay off: the later, the worse the deal.") \
    X(S_MD_SCHOOL, "Ofícios", "Trades") \
    X(S_MD_SCHOOL_IS, "Engenheiro, carregador, batedor e médico: cada um muito bom em uma coisa.", "Engineer, carrier, scout and medic: each very good at one thing.") \
    X(S_MD_SCHOOL_COSTS, "E ruim nas outras: carregador não colhe, batedor quase não carrega.", "And bad at the others: a carrier does not gather, a scout hardly carries.") \
    X(S_MD_TUNNELS, "Túneis", "Tunnels") \
    X(S_MD_TUNNELS_IS, "Cavar paredes, tirar pedra delas e levar a carga por canos.", "Dig through walls, get stone out of them and send loads through pipes.") \
    X(S_MD_TUNNELS_COSTS, "O atalho que você abre serve à rival também.", "The shortcut you open serves the rival too.") \
    X(S_MD_ATLAS, "Atlas", "Atlas") \
    X(S_MD_ATLAS_IS, "O mapa inteiro agora, e route(x, y): o primeiro passo do caminho mais curto.", "The whole map now, and route(x, y): the first step of the shortest way.") \
    X(S_MD_ATLAS_COSTS, "Não traz nada para comer nem para brigar, e as paredes mudam a cada rodada.", "It brings nothing to eat or to fight with, and the walls change every round.") \
    X(S_TK_NONE, "sem tarefa", "no task") \
    X(S_TK_SEQUENCE, "Sequência", "Sequence") \
    X(S_TK_SIEVE, "Peneira", "Sieve") \
    X(S_TK_VAULT, "Cofre", "Vault") \
    X(S_TK_CLOCK, "Relógio", "Clock") \
    X(S_TK_SUPPLY, "Encomenda", "Supply") \
    X(S_TK_RAIN, "Chuva de telhas", "Rain of tiles") \
    X(S_TK_PRESS, "Aperte %s%s.", "Press %s%s.") \
    X(S_TK_ALL, "todas as marcas", "every mark") \
    X(S_TK_EVEN, "só as marcas de número par", "only the marks with an even number") \
    X(S_TK_ODD, "só as marcas de número ímpar", "only the marks with an odd number") \
    X(S_TK_THREES, "só as marcas de número múltiplo de 3", "only the marks whose number is a multiple of 3") \
    X(S_TK_BIG, "só as marcas de número maior que 50", "only the marks with a number above 50") \
    X(S_TK_LEANING, "só as marcas em que a dezena é maior que a unidade", "only the marks whose tens digit is greater than the ones digit") \
    X(S_TK_ANY, ", na ordem que quiser", ", in any order") \
    X(S_TK_SMALL, ", da menor para a maior", ", from the smallest to the largest") \
    X(S_TK_LARGE, ", da maior para a menor", ", from the largest to the smallest") \
    X(S_TK_LAST_DIGIT, ", em ordem crescente do último algarismo", ", by their last digit, smallest first") \
    X(S_TK_DIGIT_SUM, ", em ordem crescente da soma dos algarismos", ", by the sum of their digits, smallest first") \
    X(S_TK_WHEN, " E só em turnos múltiplos de %d.", " And only on turns that are multiples of %d.") \
    X(S_TK_WHEN_REST, " E só quando o resto de turn() por %d é %d.", " And only when turn() divided by %d leaves %d.") \
    X(S_TK_VAULT_RULE, "Há %d marcas. Ponha um rato em cada uma e aperte todas no mesmo turno.", "There are %d marks. Put a rat on each and press them all in the same turn.") \
    X(S_TK_SUPPLY_RULE, "Leve %s até as marcas. O número é quanto cada uma pede: em cima dela, press() solta a carga.", "Take %s to the marks. The number is how much each asks for: standing on it, press() leaves the load.") \
    X(S_TK_RAIN_RULE, "Do turno %d ao %d cai telha em toda célula em que (%s + %s + turn()) %% %d == %d. Leve no máximo %d.", "From turn %d to %d a tile falls on every cell where (%s + %s + turn()) %% %d == %d. Take %d at most.") \
    X(S_TK_RISK, "Apertar errado apaga as marcas acesas e fere o rato.", "A wrong press puts the marks out and hurts the rat.") \
    X(S_TK_RISK_VAULT, "Apertar com uma marca vazia fere quem apertou.", "Pressing while a mark is empty hurts whoever pressed.") \
    X(S_TK_RISK_SUPPLY, "Soltar outro material fere o rato.", "Leaving another material hurts the rat.") \
    X(S_TK_RISK_RAIN, "Cada telha tira um ponto de vida.", "Each tile takes a point of health.") \
    X(S_TK_HEAD, "Rodada %d: %s.", "Round %d: %s.") \
    X(S_TK_WORDS, "Você tem marks(), mark_x(i), mark_y(i), mark_value(i), mark_done(i), press(), stay(), e claim(i) e on_mark(i) em lib.c.", "You have marks(), mark_x(i), mark_y(i), mark_value(i), mark_done(i), press(), stay(), and claim(i) and on_mark(i) in lib.c.") \
    X(S_TK_WORDS_VAULT, "Você tem marks(), mark_x(i), mark_y(i), mark_taken(i), press(), stay(), e claim(i) e on_mark(i) em lib.c.", "You have marks(), mark_x(i), mark_y(i), mark_taken(i), press(), stay(), and claim(i) and on_mark(i) in lib.c.") \
    X(S_TK_WORDS_RAIN, "Você tem turn(), my_x(), my_y(), move(d), stay(), e can_step(d), dx(d) e dy(d) em lib.c.", "You have turn(), my_x(), my_y(), move(d), stay(), and can_step(d), dx(d) and dy(d) in lib.c.") \
    X(S_RN_TITLE, "RODADA %d DE %d", \
      "ROUND %d OF %d") \
    X(S_RN_POINTS, "pontos", \
      "points") \
    X(S_RN_FIRST, "A colônia sabe pouco, e aprende uma coisa a cada rodada.", "The colony knows little, and learns a thing each round.") \
    X(S_RN_BOTH_DID, "As duas colônias resolveram a última tarefa.", "Both colonies solved the last task.") \
    X(S_RN_ONLY_YOU, "Só você resolveu a última tarefa: ela tem uma carta a menos.", "Only you solved the last task: it has one card less.") \
    X(S_RN_ONLY_THEY, "Só a rival resolveu a última: você tem uma carta a menos.", "Only the rival solved the last one: you have a card less.") \
    X(S_RN_NOBODY_DID, "Ninguém resolveu a última tarefa: uma carta a menos a cada.", "Nobody solved the last task: one card less for each.") \
    X(S_RN_NO_CARD, "Esta carta era de quem resolvesse a última tarefa.", \
      "This card was for whoever solved the last task.") \
    X(S_RN_LOCKED_WORD, " Nesta run, só com o módulo %s.", " In this run, only with the module %s.") \
    X(S_RN_MODE_AUTO, "autônomo: só para quando a rodada vira", "autonomous: stops only when the round turns") \
    X(S_RP_TIP_SEALS, "Os selos decidiram: cada tarefa vale 10 pontos e os bytes do prêmio. Comece a rodada por tarefa.c e ensaie antes de jogar.", "The seals decided it: each task is worth 10 points and bytes. Begin a round with tarefa.c, and rehearse.") \
    X(S_RN_TAKEN_BACK, "De volta à run contra %s: rodada %d de %d, turno %d. B monta outra batalha.", "Back to the run against %s: round %d of %d, turn %d. B sets up another battle.") \
    X(S_RN_NEW_BUILD, "Build %d vale a partir do turno %d.", "Build %d counts from turn %d on.") \
    X(S_RN_GIVE_UP, "Há uma run no turno %d. A mesma tecla de novo larga essa e começa outra.", "There is a run at turn %d. The same key again drops it and starts another.") \
    X(S_RN_BEHIND, "Há uma run no turno %d. ESC volta para ela; Enter larga essa e começa outra.", "There is a run at turn %d. ESC goes back to it; Enter drops it and starts another.") \
    X(S_RN_KIT, "Traz", "Brings") \
    X(S_RN_CHARGE, "de carga", \
      "of charge") \
    X(S_RN_BYTES, " %d  Nenhum módulo, só %d bytes agora. ", \
      " %d  No module, only %d bytes now. ") \
    X(S_RN_TASK_NEXT, "A tarefa desta rodada será %s. %s", \
      "This round's task will be %s. %s") \
    X(S_RN_TASK_TITLE, "A TAREFA: %s", \
      "THE TASK: %s") \
    X(S_RN_PRIZE, "Quem resolver primeiro leva %d bytes e um selo, que vale %d pontos. O segundo, o selo e %d bytes.", \
      "Whoever solves it first gets %d bytes and a seal worth %d points. The second, the seal and %d bytes.") \
    X(S_RN_NOT_TOLD, "Nenhuma função conta a regra ao programa: mark_value(i) dá o número da marca, e o resto é você quem escreve.", \
      "No function tells the program the rule: mark_value(i) gives a mark's number, and the rest is yours to write.") \
    X(S_RN_NOT_TOLD_RAIN, "Nenhuma função conta a regra ao programa: a conta é você quem escreve.", \
      "No function tells the program the rule: the sum is yours to write.") \
    X(S_RN_TO_WRITE, "Para escrever agora:", \
      "To write now:") \
    X(S_RN_ALL_WRITTEN, "Nada por escrever: confira se ainda serve.", \
      "Nothing left to write: check that it still fits.") \
    X(S_RN_FILE_TASK, "a regra acima, em C", \
      "the rule above, in C") \
    X(S_RN_FILE_BOT, "o seu programa ainda pede algo", "your program has a TODO too") \
    X(S_RN_FILE_MODULE, "as palavras novas do módulo", \
      "the module's new words") \
    X(S_RN_ENTER_WRITES, " Enter abre o editor no lugar certo ", \
      " Enter opens the editor at the right place ") \
    X(S_RN_RIVAL_TITLE, "DO OUTRO LADO: %s", \
      "ACROSS THE MAP: %s") \
    X(S_RN_RIVAL_START, "Ela começa com as mesmas palavras, o mesmo mapa e a mesma tarefa, e também escreve a cada rodada. Quando escolher um módulo, você vê qual foi.", \
      "It starts with the same words, the same map and the same task, and writes every round too. When it picks a module, you will see which.") \
    X(S_RN_RIVAL_LAST, "Última rodada: não há mais cartas. A tarefa junta duas regras e paga em dobro. Bytes parados no ninho valem metade: gaste.", \
      "Last round: there are no more cards. The task joins two rules and pays double. Idle bytes in the nest are worth half: spend them.") \
    X(S_RN_RIVAL_TOOK, "Ela ficou com: %s", \
      "It took: %s") \
    X(S_RN_HELP_CARDS, "← → escolhem  1-3 carta  4 bytes  Enter fica com ela  F3 perdas  F4 palavras  ESC vê o mapa", \
      "← → choose  1-3 card  4 bytes  Enter takes it  F3 losses  F4 words  ESC sees the map") \
    X(S_RN_HELP_TASK, "Enter abre o editor  F3 perdas  F4 palavras  ESC olha o mapa antes", \
      "Enter opens the editor  F3 losses  F4 words  ESC looks at the map first") \
    X(S_RN_LOOKING, "Olhe o mapa à vontade. Espaço volta à mesa.", \
      "Look at the map as long as you like. Space goes back to the table.") \
    X(S_RN_WRITE, "A regra está à esquerda; onde há TODO, falta código. Ctrl+E ensaia, Ctrl+P joga, F7 anda um turno.", \
      "The rule is on the left; a TODO is code to write. Ctrl+E rehearses, Ctrl+P plays, F7 steps.") \
    X(S_RN_WRITE_BOTH, "%s também está aberto, com as palavras novas: Ctrl+Tab. Ctrl+E ensaia, Ctrl+P joga.", \
      "%s is open too, with the new words: Ctrl+Tab. Ctrl+E rehearses, Ctrl+P plays.") \
    X(S_RN_WRITE_BOTH_AGAIN, "%s voltou como você deixou na última vez: Ctrl+Tab. Ctrl+E ensaia, Ctrl+P joga.", \
      "%s is back as you left it last time: Ctrl+Tab. Ctrl+E rehearses, Ctrl+P plays.") \
    X(S_RN_STILL_TODO, "%s ainda tem um TODO, e a rodada começa agora. Jogar de novo vai assim mesmo.", \
      "%s still has a TODO, and the round starts now. Play again to go on as it is.") \
    X(S_RN_SHELVED, "%s usava palavras de módulos que esta run ainda não tem: foi para guardados/, e o inicial voltou.", \
      "%s used words of modules this run does not have yet: it went to guardados/, and the first one is back.") \
    X(S_RN_NO_ROOM, "O projeto está cheio: apague arquivos com Ctrl+T para caber o da rodada.", \
      "The project is full: delete files with Ctrl+T so that the round's fits.") \
    X(S_RN_REHEARSING, "Ensaio: %d turnos com o código de agora. Nada disto vale.", \
      "Rehearsal: %d turns with the code as it is. None of this counts.") \
    X(S_RN_REHEARSED, "Ensaio de %d turnos: marcas %d/%d, %d erro(s), %+d bytes. Escreva ou jogue: volta ao turno %d.", \
      "Rehearsal of %d turns: marks %d/%d, %d mistake(s), %+d bytes. Write or play: back to turn %d.") \
    X(S_RN_REHEARSED_RAIN, "Ensaio de %d turnos: %d telha(s) na cabeça, %+d bytes. Escreva ou jogue: volta ao turno %d.", \
      "Rehearsal of %d turns: %d tile(s) on the head, %+d bytes. Write or play: back to turn %d.") \
    X(S_RN_REHEARSED_SOLVED, "Ensaio de %d turnos: a tarefa sai, com %+d bytes. Escreva ou jogue: volta ao turno %d.", \
      "Rehearsal of %d turns: the task gets done, with %+d bytes. Write or play: back to turn %d.") \
    X(S_RN_BACK, "De volta ao turno %d. Agora vale.", \
      "Back at turn %d. Now it counts.") \
    X(S_RN_NO_REHEARSAL, "Não há mais ensaios nesta rodada: agora é para valer.", \
      "No rehearsals left in this round: now it is for real.") \
    X(S_RN_SOLVED, "TAREFA RESOLVIDA: +%d bytes e um selo. Agora é crescer até a próxima rodada.", \
      "TASK SOLVED: +%d bytes and a seal. Now grow until the next round.") \
    X(S_RN_THEY_SOLVED, "%s resolveu a tarefa antes: para você ainda há o selo e metade dos bytes.", \
      "%s solved the task first: for you there are still the seal and half the bytes.") \
    X(S_RN_SLIPPED, "Pausa no turno %d. %s A regra está no painel da esquerda.", \
      "Paused at turn %d. %s The rule is on the left.") \
    X(S_RN_WON, "Run vencida, %d a %d, com %d selo(s) de %d. Espaço começa outra, com outras cartas.", \
      "Run won, %d to %d, with %d seal(s) of %d. Space starts another, with other cards.") \
    X(S_RN_LOST, "Run perdida, %d a %d, com %d selo(s) de %d. Espaço tenta outra; H mostra onde foi.", \
      "Run lost, %d to %d, with %d seal(s) of %d. Space tries another; H shows where.") \
    X(S_RN_DONE, "resolvida", \
      "solved") \
    X(S_RN_TILES, "telhas %d/%d", \
      "tiles %d/%d") \
    X(S_RN_LINE, "%d/%d %s · você %s · rival %s · vira em %d", \
      "%d/%d %s · you %s · rival %s · turns in %d") \
    X(S_RN_PANEL, "RODADA %d/%d · %s", \
      "ROUND %d/%d · %s") \
    X(S_RN_SMALL_1, "%s · vira em %d", \
      "%s · turns in %d") \
    X(S_RN_SMALL_RIVAL_DID, "rival: feita · ensaios %d", "rival: yes · rehearsals %d") \
    X(S_RN_SMALL_RIVAL_NOT, "rival: não · ensaios %d", "rival: no · rehearsals %d") \
    X(S_RN_NOTHING_LEFT, "nada por escrever", \
      "nothing left to write") \
    X(S_RN_FILE_OPEN, "TODO em %s", \
      "TODO in %s") \
    X(S_RN_WHAT_NOW, "F2 escreve · E ensaia %d turnos (%d) · Espaço joga", \
      "F2 writes · E rehearses %d turns (%d) · Space plays") \
    X(S_RN_REPORT, "%s: %d selo(s) de %d. ", \
      "%s: %d seal(s) of %d. ") \
    X(S_RN_MARK, "marca %d: número %d, %s", \
      "mark %d: number %d, %s") \
    X(S_RN_MARK_DONE, "feita", \
      "done") \
    X(S_RN_MARK_OPEN, "por fazer", \
      "to do") \
    X(S_RA_BYTES, "Só bytes: ela cresce agora e não muda de jeito.", \
      "Only bytes: it grows now and plays the same.") \
    X(S_RA_SPELLS, "Um desenho precisa de ratos parados: quem morde um deles desfaz o feitiço.", \
      "A pattern needs rats standing still: biting one of them undoes the spell.") \
    X(S_RA_MONUMENT, "De pé no fim, vale 56 pontos. Soldados derrubam; ou resolva mais tarefas e passe na frente.", \
      "Standing at the end, it is worth 56 points. Soldiers bring it down; or solve more tasks and get ahead.") \
    X(S_RA_WALLS, "Torre só pega quem chega perto: não passe pelo ninho dela.", \
      "A tower only reaches who comes near: keep away from its nest.") \
    X(S_RA_BARRACKS, "Vem soldado. Compare enemy_distance() com 4 e recue, ou morda em dupla perto do ninho.", \
      "Soldiers are coming. Retreat when an enemy is within 4, or bite in pairs near the nest.") \
    X(S_RA_WORKSHOP, "Os ratos dela vão carregar mais. Chegue antes aos farelos do meio.", \
      "Its rats will carry more. Get to the crumbs in the middle first.") \
    X(S_RA_INNS, "Vai ter mais ratos. Fazendas suas seguram a comparação.", \
      "It will have more rats. Farms of yours keep up.") \
    X(S_RA_LIBRARY, "Demora a render: ganhe vantagem agora, nas próximas duas tarefas.", \
      "It pays off late: get ahead now, in the next two tasks.") \
    X(S_RA_SCHOOL, "Cada ofício é ruim em algo. Batedor quase não morde: ataque sem medo.", \
      "Each trade is bad at something. A scout hardly bites: attack without fear.") \
    X(S_RA_TUNNELS, "Ela abre atalhos, e eles servem a você também.", \
      "It opens shortcuts, and they serve you too.") \
    X(S_RA_ATLAS, "Ela já sabe onde está tudo. Colha primeiro o que fica no caminho dela.", \
      "It knows where everything is. Gather first what lies on its way.") \
    X(S_BT_FREE, "modo livre", \
      "free mode") \
    X(S_BT_RUN, "run", \
      "run") \
    X(S_BT_NOTE_RUN, "Run: cinco rodadas. A colônia começa com poucas palavras; a cada rodada vem uma tarefa nova, você escolhe um módulo e escreve o código que o usa.", \
      "Run: five rounds. The colony starts with few words; each round brings a new task, you choose a module and write the code that uses it.") \
    X(S_BT_NOTE_CONQUEST, "Conquista: oito setores em fila, e cada um é uma run. A colônia leva adiante o que pesquisou e parte dos bytes.", \
      "Conquest: eight sectors in a row, each of them a run. The colony takes along what it researched and part of the bytes.") \
    X(S_BT_NOTE_FREE, "Modo livre: tudo desbloqueado e o mesmo programa do começo ao fim. É aqui que se joga contra versões suas, outros saves e visitantes, e onde fica a liga.", \
      "Free mode: everything unlocked and one program from start to end. Here you play against your own versions, other saves and visitors, and here is the league.") \
    X(S_AU_NAME, "autônoma", "autonomous") \
    X(S_AU_NOTE, "Escreva uma vez, compile e assista: do primeiro ao último turno o programa não muda. Ele tem de reagir sozinho ao que o jogo avisa, com as funções on_ e com event().", \
      "Write once, build and watch: from the first turn to the last the program does not change. It has to react by itself to what the game tells, with the on_ functions and event().") \
    X(S_AU_RECORD, "Autônomas: %d até o fim, %d vencida(s).", "Autonomous: %d to the end, %d won.") \
    X(S_AU_STARTED, "R-07: %s está do outro lado. Escreva tudo agora: no primeiro turno o programa é lacrado. Espaço começa.", \
      "R-07: %s is across the map. Write it all now: at the first turn the program is sealed. Space starts.") \
    X(S_AU_SEALED, "lacrado até o fim", "sealed to the end") \
    X(S_AU_SEALED_OTHER, "lacrado · código mudou", "sealed · code changed") \
    X(S_AU_BUILT_LATER, "Compila. Esta partida segue com o programa lacrado: a mudança vale na próxima.", \
      "It builds. This match goes on with the sealed program: the change is for the next one.") \
    X(S_AU_NO_RETAKE, "Numa partida autônoma não se retoma a rodada: o programa responde sozinho. No modo livre, sim.", \
      "In an autonomous match rounds are not retaken: the program answers alone. In free mode, they are.") \
    X(S_AU_TOLD, "T%d: %s", "T%d: %s") \
    X(S_AU_TOLD_HEARD, "T%d: %s  → %s responde", "T%d: %s  → %s answers") \
    X(S_AU_TOLD_MISSED, "T%d: %s  → sem %s no programa", "T%d: %s  → no %s in the program") \
    X(S_AU_WORST, "%s: aconteceu %d× e não havia função para ouvir. F3, Eventos, avisos, mostra todos.", \
      "%s: it happened %d× and there was no function to hear it. F3, Events, notices, shows them all.") \
    X(S_MO_EV_TOLD, "avisos", "notices") \
    X(S_MO_TOLD_HEAD, "O QUE O JOGO AVISOU", "WHAT THE GAME TOLD") \
    X(S_MO_TOLD_HEARD, "ouvidos", "heard") \
    X(S_MO_TOLD_MISSED, "sem função", "no function") \
    X(S_MO_TOLD_NOTE, "Sem função não é erro: perguntar event() ou enemy_x() a cada turno também serve, e custa passos. Enter abre a função.", \
      "No function is not a mistake: asking event() or enemy_x() every turn works too, and costs steps. Enter opens the function.") \
    X(S_MO_TOLD_NO_CODE, "%s não está no seu programa. Digite o nome no editor e ele completa.", "%s is not in your program. Type its name in the editor and it completes the rest.") \
    X(S_RN_NOTE_ALLY, "Metade dos ratos é de um aliado. Ele escreve a economia e os módulos, mas não leu a tarefa: essa é sua. Só da chuva ele foge sozinho. A vitória não entra no recorde.", \
      "Half the rats are an ally's. It writes the economy and the modules, but has not read the task: that one is yours. Only from the rain it runs by itself. The win does not count for the record.") \
    X(S_BT_NOTE_RUN_FOE, "Cada rival tem suas preferências de módulo, e escreve a cada rodada como você.", \
      "Each rival has modules it likes, and writes every round as you do.") \
    X(S_BT_RUN_RECORD, "Runs: %d, vitórias: %d. Mais selos em uma: %d de %d.", \
      "Runs: %d, wins: %d. Most seals in one: %d of %d.") \
    X(S_BT_LEAGUE_FREE, "A bancada, a liga e as versões são do modo livre: mude a Partida.", \
      "The bench, the league and the versions belong to free mode: change the Match.") \
    X(S_BT_HELP_RUN, "↑ ↓ escolhem  ← → mudam  Enter começa  ESC volta", \
      "↑ ↓ choose  ← → change  Enter starts  ESC goes back") \
    X(S_RN_HELP_OPS, "Espaço joga  F7 turno  E ensaia  M modo  +/- ritmo  Z zoom  F10 mapa  Tab rato  H replay", \
      "Space plays  F7 turn  E rehearses  M mode  +/- speed  Z zoom  F10 map  Tab rat  H replay") \
    X(S_RN_HELP_CODE, "Ctrl+P joga  Ctrl+E ensaia  F7 turno  Ctrl+Tab aba  F6 erro  F10 foco  F4 palavras  F1 mapa", "Ctrl+P plays  Ctrl+E rehearses  F7 turn  Ctrl+Tab tab  F6 error  F10 focus  F4 words  F1 map") \
    X(S_EV_QUARRIED, "%s tirou %d de pedra da parede.", "%s got %d stone out of the wall.") \
    X(S_EV_SALVAGED, "%s desmontou: %s. Metade do material voltou.", "%s took apart: %s. Half of the material came back.") \
    X(S_EV_LOOT, "%s recolheu %d de sucata.", "%s picked up %d scrap.") \
    X(S_EV_CRAFT_STARTED, "%s começou uma peça: %s.", "%s started a piece: %s.") \
    X(S_EV_CRAFTED, "%s terminou uma peça comum: %s.", "%s finished a plain piece: %s.") \
    X(S_EV_CRAFTED_FINE, "%s terminou uma peça fina: %s, qualidade %d.", "%s finished a fine piece: %s, quality %d.") \
    X(S_EV_EQUIPPED, "%s vestiu: %s.", "%s put on: %s.") \
    X(S_EV_ADOPTED, "%s escolheu a vocação: %s.", "%s took up a vocation: %s.") \
    X(S_EV_MONUMENT, "%s ergueu um monumento. Se ele ficar de pé por %d turnos, vence.", \
                     "%s raised a monument. If it stands for %d turns, that side wins.") \
    X(S_EV_FED, "%s comeu na cozinha e recuperou o fôlego.", "%s ate at the kitchen and got its breath back.") \
    X(S_KIND_INN, "estalagem", "inn") \
    X(S_KIND_PIPE, "cano", "pipe") \
    X(S_UNIT_FOES, "A colônia rival", "The rival colony") \
    X(S_RO_CALM, "calmaria", "calm") \
    X(S_RO_CAVE_IN, "desabamento", "cave-in") \
    X(S_RO_OPENING, "passagens", "openings") \
    X(S_RO_FEAST, "fartura", "feast") \
    X(S_RO_DROUGHT, "seca", "drought") \
    X(S_RO_BLACKOUT, "apagão", "blackout") \
    X(S_RO_JAMMING, "interferência", "jamming") \
    X(S_RO_COLD, "frio", "cold") \
    X(S_RO_SWARM, "praga", "swarm") \
    X(S_RO_SALE, "feira", "sale") \
    X(S_RA_CALM, "Nada fora do lugar. Boa hora para obras que demoram a pagar.", \
                 "Nothing out of place. A good time for works that pay off slowly.") \
    X(S_RA_CAVE_IN, "Caíram paredes onde havia caminho. Quem decorou a rota vai bater nelas.", \
                    "Walls fell where there was a way. Whoever learned the route by heart will hit them.") \
    X(S_RA_OPENING, "Paredes viraram chão. Há atalhos, para você e para o rival.", \
                    "Walls became floor. There are shortcuts, for you and for the rival.") \
    X(S_RA_FEAST, "Migalhas novas no mapa, longe da vista. Explorar rende mais que esperar.", \
                  "New crumbs on the map, out of sight. Exploring pays more than waiting.") \
    X(S_RA_DROUGHT, "As fazendas não produzem. Quem vive delas precisa voltar a colher.", \
                    "Farms produce nothing. Whoever lives off them has to gather again.") \
    X(S_RA_BLACKOUT, "Um sexto dos passos. Varrer o mapa inteiro não cabe no turno: guarde o que já achou.", \
                     "A sixth of the steps. Scanning the whole map does not fit a turn: keep what was found.") \
    X(S_RA_JAMMING, "nearest_x, nearest_y e route respondem -1. Percorra a matriz com look().", \
                    "nearest_x, nearest_y and route answer -1. Walk the matrix with look().") \
    X(S_RA_COLD, "A manutenção dobra. Estalagens seguram o frio; ratos demais, não.", \
                 "Upkeep doubles. Inns hold the cold back; too many rats do not.") \
    X(S_RA_SWARM, "Insetos à solta. Torre e soldado valem mais que fazenda nesta rodada.", \
                  "Bugs on the loose. Towers and soldiers are worth more than farms this round.") \
    X(S_RA_SALE, "Uma instalação custa a metade. price() já diz o preço de hoje.", \
                 "One kind of building costs half. price() already tells today's price.") \
    X(S_SP_NONE, "nenhum", "none") \
    X(S_SP_FLOW, "Corrente", "Flow") \
    X(S_SP_RUSH, "Investida", "Rush") \
    X(S_SP_SHIELD, "Escudo", "Shield") \
    X(S_SP_SWEEP, "Faxina", "Sweep") \
    X(S_SP_FORK, "Fork", "Fork") \
    X(S_EV_SPECIES, "%s em (%d,%d), grau %d.", "%s at (%d,%d), rank %d.") \
    X(S_EV_SETTLED, "Nova colmeia em (%d,%d).", "New hive at (%d,%d).") \
    X(S_EV_MUTATION, "Evolução em (%d,%d), nível %d.", "Evolution at (%d,%d), level %d.") \
    X(S_EV_COMPONENT, "Coleta de %s em (%d,%d). Estoque %d.", "%s recovered at (%d,%d). Stock %d.") \
    X(S_EV_HYBRID, "Oficina usou %s em uma receita híbrida.", "Workshop used %s in a hybrid recipe.") \
    X(S_EV_RECYCLED, "Desmonte de %s, qualidade %d.", "Recycled %s, grade %d.") \
    X(S_EV_CONTROL, "Começou a contagem para vencer %s.", "Countdown to victory %s started.") \
    X(S_MO_OCCUPATION, "Setores %d/9  Domínio %d/%d  Economia %d/10", "Sectors %d/9  Control %d/%d  Economy %d/10") \
    X(S_MO_HIVE, "Colmeia %d (%d,%d) B%d T%d G%04X", "Hive %d (%d,%d) B%d T%d G%04X") \
    X(S_RP_OLD_ECONOMY, "Duas fazendas e reserva de 24 bytes por 10 turnos. Ataque a produção para interromper a sequência.", "Two farms and 24 bytes in reserve for 10 turns. Attack production to break the streak.") \
    X(S_RP_OLD_TERRITORY, "Cinco setores livres de rivais por 8 turnos. Entre em um setor inimigo para contestá-lo.", "Five uncontested sectors for 8 turns. Enter an enemy sector to contest it.") \
    X(S_RP_TIP_ECONOMY, "Duas fazendas e reserva de 18 bytes em 12x12 ou 24 nos demais por 10 turnos. Ataque a produção para interromper a sequência.", "Two farms and 18 bytes in reserve on 12x12 or 24 elsewhere for 10 turns. Attack production to break the streak.") \
    X(S_RP_TIP_TERRITORY, "Cinco setores livres de rivais por 6 turnos. Entre em um setor inimigo para contestá-lo.", "Five uncontested sectors for 6 turns. Enter an enemy sector to contest it.") \
    X(S_MO_FILTER, "filtro: %s", "filter: %s") \
    X(S_MO_FILTER_ALL, "todas", "all") \
    X(S_MO_FILTER_ALLOCS, "com alocação", "allocating") \
    X(S_MO_FILTER_HOT, "as mais caras", "costliest") \
    X(S_AR_WATCH, "Vigia: %s", "Watch: %s") \
    X(S_AR_WATCH_AT, "%s[%d]", "%s[%d]") \
    X(S_AR_WATCH_RANGE, "%s[%d..%d]", "%s[%d..%d]") \
    X(S_AR_WATCH_LOCAL, "local", "own") \
    X(S_AR_WATCH_BOARD, "mural", "board") \
    X(S_AR_WATCH_STOP, "Memória vigiada acessada no turno %d: %s. A partida parou.", \
                        "Watched memory accessed on turn %d: %s. The match stopped.") \
    X(S_AR_WATCH_OFF, "Vigia de memória removido.", "Memory watch cleared.") \
    X(S_MO_ACCESS_LOCAL, "r%d local: %s", "r%d own: %s") \
    X(S_MO_ACCESS_BOARD, "r%d mural: %s", "r%d board: %s") \
    X(S_MO_ACCESS_READ, "leu[%d]=%d", "read[%d]=%d") \
    X(S_MO_ACCESS_WRITE, "gravou[%d] %d->%d", "wrote[%d] %d->%d") \
    X(S_RP_FIELD, "Dano %d  Armadas %d  Desarmes %d", "Damage %d  Set %d  Disarmed %d") \
    X(S_BN_ACTIVE, "passos/rato-turno", "steps/rat-turn") \
    X(S_BN_ECOLOGY, " E ecologia / placar ", " E ecology / scores ") \
    X(S_BN_SIGHTINGS, "Avistamentos / componentes obtidos", "Sightings / components recovered") \
    X(S_BN_LAID, "Armadilhas montadas", "Traps set") \
    X(S_BN_DISARMED, "Desarmes", "Traps disarmed") \
    X(S_BN_HYBRIDS, "Receitas híbridas", "Hybrid recipes") \
    X(S_BN_RECLAIMED, "Peças recicladas", "Items recycled") \
    X(S_BN_EQUIPPED, "ratos equipados", "equipped rats") \
    X(S_EV_DUG, "%s abriu a parede em (%d,%d).", "%s dug through the wall at (%d,%d).") \
    X(S_EV_HEALED, "%s foi cuidado: +%d de vida.", "%s was looked after: +%d health.") \
    X(S_EV_ROUND, "A rodada virou: %s.", "The round turned: %s.") \
    X(S_EV_CAST, "%s lançou %s.", "%s cast %s.") \
    X(S_EV_STUMBLED, "A rival reescreveu o código e ele não compilou: parada por %d turnos.", \
                     "The rival rewrote its code and it did not build: stopped for %d turns.") \
    X(S_REF_SPELL, "o feitiço em vigor na sua colônia não deixa", "your colony's own spell does not allow it") \
    X(S_REF_NO_PATTERN, "não há ratos no desenho que o feitiço pede", "no rats stand in the pattern the spell asks for") \
    X(S_REF_NO_SCHOOL, "um ofício se aprende ao lado do ninho; o de soldado, ao lado de um quartel pronto", \
      "a trade is learned beside the nest; a soldier's, beside a finished barracks") \
    X(S_TRAIT_WORKER, "aprende ofícios: train()", "learns a trade: train()") \
    X(S_TRAIT_SCOUT, "torre só o vê de perto", "towers see it only near") \
    X(S_TRAIT_SOLDIER, "abriga quem está ao lado", "shelters who is beside it") \
    X(S_TRAIT_ENGINEER, "começa obra por 3/4", "starts a work for 3/4") \
    X(S_TRAIT_CARRIER, "não paga pedágio no cano", "pays no toll at a pipe") \
    X(S_TRAIT_MEDIC, "cura e esfria a cabeça", "mends, and cools heads") \
    X(S_EV_OVERHEATED, "%s pensou demais e esquentou: perde o próximo turno.", "%s thought too hard and overheated: it loses the next turn.") \
    X(S_EV_TRAINED, "%s aprendeu um ofício: %s.", "%s learned a trade: %s.") \
    X(S_REF_NO_CHARGE, "falta carga", "there is not enough charge") \
    X(S_REF_NO_WALL, "não há parede que se possa cavar em (%d,%d)", "there is no wall to dig at (%d,%d)") \
    X(S_KIND_WORKER, "operário", "worker") \
    X(S_KIND_SCOUT, "explorador", "scout") \
    X(S_KIND_SOLDIER, "soldado", "soldier") \
    X(S_KIND_ENGINEER, "engenheiro", "engineer") \
    X(S_KIND_CARRIER, "carregador", "carrier") \
    X(S_KIND_MEDIC, "médico", "medic") \
    X(S_TECH_MAP, "cartografia", "cartography") \
    X(S_TECH_CHEEKS, "bochecha grande", "big cheeks") \
    X(S_TECH_TEETH, "dentes afiados", "sharp teeth") \
    X(S_TECH_CLOCK, "relógio rápido", "fast clock") \
    X(S_EV_MOVED, "%s andou para (%d,%d).", "%s moved to (%d,%d).") \
    X(S_EV_INVALID, "%s: ação recusada (linha %d): %s.", "%s: action refused (line %d): %s.") \
    X(S_EV_COLLISION, "%s ficou parado: %s também queria (%d,%d) e teve a vez neste turno.", \
                      "%s stayed put: %s also wanted (%d,%d) and had the turn this time.") \
    X(S_EV_BLOCKED, "%s não andou: %s ficou parado em (%d,%d).", "%s did not move: %s stayed at (%d,%d).") \
    X(S_EV_SWAP, "%s e %s tentaram trocar de lugar; ninguém passa pelo outro.", \
                 "%s and %s tried to swap places; nobody walks through anybody.") \
    X(S_EV_GATHERED, "%s pegou %s em (%d,%d) (carga %d).", "%s took %s at (%d,%d) (cargo %d).") \
    X(S_EV_CONTESTED, "%s chegou tarde ao depósito (%d,%d): os bytes acabaram antes da sua vez.", \
                      "%s was late to the deposit (%d,%d): the bytes ran out before its turn.") \
    X(S_EV_DEPLETED, "O depósito em (%d,%d) se esgotou.", "The deposit at (%d,%d) ran dry.") \
    X(S_EV_FULL, "%s está com a carga cheia (%d/%d).", "%s has a full load (%d/%d).") \
    X(S_EV_DELIVERED, "%s entregou no ninho: %d de %s.", "%s delivered to the nest: %d %s.") \
    X(S_EV_BITE, "%s mordeu %s: -%d de vida.", "%s bit %s: -%d health.") \
    X(S_EV_DIED, "%s caiu em (%d,%d).", "%s fell at (%d,%d).") \
    X(S_EV_EATEN, "%s comeu %d byte(s) do ninho.", "%s ate %d byte(s) from the nest.") \
    X(S_EV_SPAWNED, "Um inseto saiu de uma fresta em (%d,%d).", "A bug crawled out of a crack at (%d,%d).") \
    X(S_EV_SEEN, "A colônia avistou %s em (%d,%d).", "The colony spotted %s at (%d,%d).") \
    X(S_EV_SCRIPT, "%s: o programa falhou na linha %d e o rato ficou parado. Veja F3.", \
                  "%s: the program failed at line %d and the rat stood still. See F3.") \
    X(S_EV_DRILL, "Objetivo de batalha cumprido.", "Battle objective complete.") \
    X(S_EV_WON, "A colônia guardou o que precisava. Vitória.", "The colony stored what it needed. Victory.") \
    X(S_EV_WON_REACH, "Um rato chegou à marca. Vitória.", "A rat reached the mark. Victory.") \
    X(S_EV_WON_DEFEAT, "O último inseto caiu. Vitória.", "The last bug fell. Victory.") \
    X(S_EV_LOST_TIME, "O tempo acabou com %d de %d do objetivo.", "Time ran out with %d of %d of the goal.") \
    X(S_EV_LOST_COLONY, "Nenhum rato de pé. A colônia perdeu o setor.", "No rat left standing. The colony lost the sector.") \
    X(S_REF_BAD_DIR, "a direção %d não existe (use NORTH, EAST, SOUTH ou WEST)", \
                     "direction %d does not exist (use NORTH, EAST, SOUTH or WEST)") \
    X(S_REF_WALL, "há uma parede em (%d,%d)", "there is a wall at (%d,%d)") \
    X(S_REF_EDGE, "(%d,%d) fica fora do mapa", "(%d,%d) is off the map") \
    X(S_REF_NOT_DEPOSIT, "não há o que colher em (%d,%d)", "there is nothing to gather at (%d,%d)") \
    X(S_REF_CARGO_FULL, "a carga já está cheia (%d/%d)", "the load is already full (%d/%d)") \
    X(S_REF_NOT_NEST, "o ninho não fica em (%d,%d)", "the nest is not at (%d,%d)") \
    X(S_REF_CARGO_EMPTY, "não há carga para entregar", "there is nothing to deliver") \
    X(S_REF_NO_TARGET, "não há ninguém em (%d,%d) para morder", "nobody is at (%d,%d) to bite") \
    X(S_REF_FRIENDLY, "não se morde um rato da própria colônia", "rats do not bite their own colony") \
    X(S_REF_INTO_THING, "(%d,%d) é um depósito ou o ninho: não dá para andar por cima", \
                        "(%d,%d) is a deposit or the nest: you cannot walk onto it") \
    X(S_HELP_8, "  arena    o treino: uma colônia, uma ideia por campo", \
                "  arena    the training: one colony, one idea per field") \
    X(S_HELP_15, "  batalha  o jogo inteiro: sua colônia contra outra", \
                 "  battle   the whole game: your colony against another") \
    X(S_HELP_12, "  edit bot.c   abre o arquivo no editor; build compila", \
                 "  edit bot.c   opens the file in the editor; build compiles") \
    X(S_HELP_13, "  ls cd pwd tree cat mkdir touch rm mv: os seus arquivos", \
                 "  ls cd pwd tree cat mkdir touch rm mv: your files") \
    X(S_HELP_14, "Tab completa o que você digita; ↑ traz de volta o anterior.", \
                 "Tab completes what you type; ↑ brings back the last line.") \
    X(S_SH_USAGE, "%s: falta dizer em quê. Exemplo: %s", "%s: it needs a name. Example: %s") \
    X(S_SH_ONLY_ARENA, "Na pasta pessoal (~) só existe arena/. Entre nela com: cd arena", \
                       "The home folder (~) only holds arena/. Enter it with: cd arena") \
    X(S_SH_C_INPUT, "Aqui entram comandos. Escreva C em estudio ou abra arena e use F2 para editar o bot.", "Type commands here. Write C in studio or open arena and press F2 to edit your bot.") \
    X(S_SH_BEFORE_RM, "Antes de apagar bot.c", "Before removing bot.c") \
    X(S_SH_RESTORE_RM, "bot.c removido. Para recuperar o projeto inteiro, use restore %d.", "Removed bot.c. Use restore %d to recover the whole project.") \
    X(S_SH_IS_SOURCE, "%s é código-fonte: um texto que você lê. A máquina só executa depois que ele é compilado.", \
                      "%s is source code: text for you to read. The machine only runs it after it is compiled.") \
    X(S_SH_IS_HEADER, "%s é um cabeçalho: só declara o que outros arquivos usam, e entra na compilação com #include.", \
                      "%s is a header: it only declares what other files use, and joins the build through #include.") \
    X(S_SH_HOW_TO_RUN, "Tente: edit %s para mudar, build para compilar, e arena para ver os ratos executarem (F7).", \
                       "Try: edit %s to change it, build to compile, and arena to watch the rats run it (F7).") \
    X(S_SH_LIST_FILES, "ls mostra os arquivos desta pasta.", "ls shows the files in this folder.") \
    X(S_SH_NO_BINARY, "Aqui não há executáveis soltos: build compila o projeto todo, e os ratos o executam na arena.", \
                      "There are no loose executables here: build compiles the whole project, and the rats run it in the arena.") \
    X(S_SH_DID_YOU_MEAN, "Você quis dizer %s?", "Did you mean %s?") \
    X(S_VC_KEPT, "Versão %d guardada.", "Version %d kept.") \
    X(S_VC_NOT_KEPT, "Não consegui guardar a versão. Nada mudou.", "Could not keep the version. Nothing changed.") \
    X(S_VC_SAME, "Nada mudou desde a última versão.", "Nothing changed since the last version.") \
    X(S_VC_EMPTY, "Nenhuma versão ainda. Guarde uma com: commit o que mudou", \
                  "No versions yet. Keep one with: commit what changed") \
    X(S_VC_LOG_HINT, "diff 2 mostra o que mudou desde a versão 2; restore 2 volta para ela.", \
                     "diff 2 shows what changed since version 2; restore 2 goes back to it.") \
    X(S_VC_NO_VERSION, "Essa versão não existe. log mostra as que há.", "There is no such version. log shows them.") \
    X(S_VC_NEW_FILE, "(novo)", "(new)") \
    X(S_VC_GONE_FILE, "(apagado)", "(deleted)") \
    X(S_VC_MORE, "... e mais %d linha(s)", "... and %d more line(s)") \
    X(S_VC_NO_CHANGE, "Nada mudou desde a versão %d.", "Nothing changed since version %d.") \
    X(S_VC_BEFORE_RESTORE, "antes de voltar para a versão %d", "before going back to version %d") \
    X(S_VC_RESTORED, "O projeto voltou para a versão %d.", "The project went back to version %d.") \
    X(S_VC_BAD_NAME, "Um nome tem até 24 letras, números, - ou _, sem espaços.", \
                     "A name has up to 24 letters, digits, - or _, without spaces.") \
    X(S_VC_NO_FOLDER, "O jogo está sem pasta de dados (--no-save).", "The game has no data folder (--no-save).") \
    X(S_VC_EXPORTED, "Projeto escrito em trocas/%s.wt, na pasta de dados do jogo:", "Project written to trocas/%s.wt, in the game's data folder:") \
    X(S_VC_NOT_WRITTEN, "Não consegui escrever %s", "Could not write %s") \
    X(S_VC_NOT_READ, "Não há um projeto inteiro em %s", "There is no whole project in %s") \
    X(S_VC_BEFORE_IMPORT, "antes de importar %.24s", "before importing %.24s") \
    X(S_VC_IMPORTED, "%s agora é o seu projeto neste campo.", "%s is now your project in this field.") \
    X(S_VC_CHALLENGED, "%s é o próximo rival. batalha abre a partida.", "%s is the next rival. battle opens the match.") \
    X(S_VC_NO_TESTS, "Nenhum teste. Crie tests/bot.c com funções void test_nome(void); F4 na Arena mostra como.", \
                     "No tests. Create tests/bot.c with functions void test_name(void); F4 in the Arena shows how.") \
    X(S_VC_FAILED, "erro", "fail") \
    X(S_VC_TESTS, "%d de %d teste(s) passaram", "%d of %d test(s) passed") \
    X(S_BT_VISITOR, "Visita: %s", "Visitor: %s") \
    X(S_HELP_16, "  test         roda os testes da pasta tests/", "  test         runs the tests in tests/") \
    X(S_HELP_17, "  commit log diff restore: versões do seu projeto", "  commit log diff restore: versions of your project") \
    X(S_HELP_18, "  export import desafiar: troque projetos com amigos", "  export import challenge: trade projects with friends") \
    X(S_SH_SEE_HELP, "ajuda mostra os comandos.", "help shows the commands.") \
    X(S_STATUS_OPERATOR, "operador: %s", "operator: %s") \
    X(S_HELPBAR, "F1 idioma  F2 CRT  F3 movimento  F4 contraste  F9 manual  F11 tela cheia  ESC menu", \
                 "F1 language  F2 CRT  F3 motion  F4 contrast  F9 handbook  F11 fullscreen  ESC menu") \
    X(S_HELP_6, "  menu     tela inicial: saves e configurações", "  menu     title screen: saves and settings") \
    X(S_HELP_9, "  manual   o Manual do Operador: teclas, C e o que fazer se travar", \
                "  handbook the Operator's Handbook: keys, C and what to do when stuck") \
    X(S_HELP_10, "  tutorial o treino com R-07 (salva e sai do jogo)", "  tutorial the practice with R-07 (saves and leaves)") \
    X(S_HELP_11, "  sair     desliga o RatOS", "  exit     shuts RatOS down") \
    X(S_KEY_HANDBOOK, "F9 manual", "F9 help") \
    X(S_STUDIO_CHANGED, "Código alterado. F5 testa a nova versão.", "Code changed. F5 tests the new version.") \
    X(S_STUDIO_CLEAR, "Ctrl+R restaurar código   Ctrl+Z desfazer   PgUp/PgDn passo", "Ctrl+R reset code   Ctrl+Z undo   PgUp/PgDn step") \
    X(S_STUDIO_DEBUG, "Ctrl+B marcar/desmarcar   Ctrl+J próxima   Ctrl+Shift+J anterior   PgUp/PgDn passo", \
                      "Ctrl+B toggle breakpoint   Ctrl+J next   Ctrl+Shift+J previous   PgUp/PgDn step") \
    X(S_STUDIO_FOCUS, "F10 sai do foco  F5 rodar  Ctrl+B parada  Ctrl+R restaurar código  Ctrl+Z desfazer  F9 manual", \
                      "F10 exit focus  F5 run  Ctrl+B breakpoint  Ctrl+R reset code  Ctrl+Z undo  F9 handbook") \
    X(S_STUDIO_MARK, "Ponto de parada na linha %d. F5 testa e abre a primeira parada gravada.", \
                     "Breakpoint on line %d. F5 tests and opens the first recorded stop.") \
    X(S_STUDIO_UNMARK, "Ponto removido da linha %d.", "Removed breakpoint on line %d.") \
    X(S_STUDIO_HIT, "Parada na linha %d  |  passo %d/%d  |  Ctrl+J avança   Ctrl+Shift+J volta", \
                    "Stopped at line %d  |  step %d/%d  |  Ctrl+J next   Ctrl+Shift+J previous") \
    X(S_STUDIO_NO_HIT, "Sem outra parada na execução gravada. Ctrl+B marca a linha do cursor.", \
                       "No other stop in the recorded run. Ctrl+B marks the cursor line.") \
    X(S_STUDIO_SHORT, "Fim do trecho gravado. Há mais passos fora do registro.", "End of the recorded trace. More steps ran beyond it.") \
    X(S_STUDIO_RUN_AGAIN, "F5 atualiza a execução antes de navegar pelas paradas.", "Press F5 to refresh the run before visiting breakpoints.") \
    X(S_STUDIO_DONE, "[OK] EXERCÍCIO CONCLUÍDO   %d/%d casos   %d passos/caso   meta %d   fazenda +%d", \
                     "[OK] EXERCISE COMPLETE   %d/%d cases   %d steps/case   target %d   farm +%d") \
    X(S_STUDIO_POINTS, "Paradas (%d)", "Breakpoints (%d)") \
    X(S_STUDIO_HELP, "F5 rodar  F6 trilha  F7 memória  F8 avançar  F10 foco  Ctrl+E ajuda  Ctrl+B parada  Ctrl+R reset", \
                     "F5 run  F6 trail  F7 memory  F8 next  F10 focus  Ctrl+E explain  Ctrl+B breakpoint  Ctrl+R reset") \
    X(S_STUDIO_HELP_LIST, "↑↓ escolhem  Enter abre  ESC ou F6 fecha", "↑↓ choose  Enter opens  ESC or F6 closes") \
    X(S_STUDIO_READY, "Pronto. F5 roda a missão; F6 mostra a trilha; F9 abre o manual.", \
                      "Ready. F5 runs the mission; F6 shows the trail; F9 opens the handbook.") \
    X(S_STUDIO_PASS, "Missão concluída. A fazenda produziu. F8 abre a próxima.", "Mission complete. The farm produced. F8 opens the next one.") \
    X(S_STUDIO_DAILY, "Missão concluída. Esta parcela já rendeu o máximo de hoje. F8 abre a próxima.", \
                      "Mission complete. This plot already gave its best today. F8 opens the next one.") \
    X(S_STUDIO_NEXT, "F8 abre a próxima missão: %s.", "F8 opens the next mission: %s.") \
    X(S_STUDIO_NEXT_FIELD, "F8 leva essa ideia para a Arena: %s.", "F8 takes this idea to the Arena: %s.") \
    X(S_STUDIO_RESET, "Código inicial de volta. Ctrl+Z desfaz.", "Back to the first code. Ctrl+Z undoes it.") \
    X(S_STUDIO_LINT, "Linha %d: %s", "Line %d: %s") \
    X(S_WORD_OTHER_STUDIO, "%s é da Arena; aqui só há ler(), a biblioteca C e a missão.", \
                           "%s is the Arena's; here there is only ler(), the C library and the mission.") \
    X(S_WORD_LOCKED, "%s: nesta run, só com o módulo %s.", "%s: in this run, only with the module %s.") \
    X(S_CARD_WHERE_COLONY, "Onde: quando as regras de colônia rodam.", "Where: where the colony rules run.") \
    X(S_CARD_WHERE_RUN, "Onde: numa run.", "Where: in a run.") \
    X(S_CARD_MODULE, "Módulo: %s.", "Module: %s.") \
    X(S_ED_BLOCK, "bloco", "block") \
    X(S_ED_SUGGEST_HELP, "Tab aceita  ↑↓ escolhem", "Tab accepts  ↑↓ choose") \
    X(S_AR_HELP_CODE, "F7 turno  F5 compilar  F6 erro  F8 seguir  Ctrl+B parada  Ctrl+T arquivos  Ctrl+F busca  F10 foco", \
                      "F7 turn  F5 build  F6 error  F8 next  Ctrl+B breakpoint  Ctrl+T files  Ctrl+F find  F10 focus") \
    X(S_TT_CONTINUE, "Continuar: %s", "Continue: %s") \
    X(S_TT_NEW, "Novo jogo", "New game") \
    X(S_TT_LOAD, "Carregar jogo", "Load game") \
    X(S_TT_HANDBOOK, "Manual do Operador", "Operator's Handbook") \
    X(S_TT_OPTIONS, "Configurações", "Settings") \
    X(S_TT_QUIT, "Sair", "Quit") \
    X(S_TT_HELP, "↑↓ escolhem  Enter confirma  G guias do R-07", "↑↓ choose  Enter confirms  G R-07 guides") \
    X(S_TT_NO_SAVE, "Sem pasta de saves: o progresso vale só até fechar o jogo.", "No save folder: progress lasts only until the game closes.") \
    X(S_TT_OPTIONS_HELP, "↑↓ escolhem  Enter ou ←→ mudam  ESC volta", "↑↓ choose  Enter or ←→ change  ESC goes back") \
    X(S_OPT_LANG, "Idioma", "Language") \
    X(S_OPT_LANG_NAME, "Português", "English") \
    X(S_OPT_KEYS, "Teclas mostradas", "Keys shown") \
    X(S_OPT_KEYS_NOTE, "Ctrl+1 a Ctrl+9 sempre valem por F1 a F9. ^5 na tela quer dizer Ctrl+5.", \
                       "Ctrl+1 to Ctrl+9 always stand for F1 to F9. ^5 on screen means Ctrl+5.") \
    X(S_OPT_CRT, "Efeito CRT", "CRT effect") \
    X(S_OPT_REST, "Suavizar o CRT ao ler código", "Soften the CRT over code") \
    X(S_OPT_MOTION, "Movimento reduzido", "Reduced motion") \
    X(S_OPT_CONTRAST, "Alto contraste", "High contrast") \
    X(S_OPT_AUDIO, "Som", "Sound") \
    X(S_OPT_MUSIC, "Música", "Music") \
    X(S_OPT_VOLUME, "Volume", "Volume") \
    X(S_OPT_MUSIC_VOLUME, "Volume da música", "Music volume") \
    X(S_OPT_SFX_VOLUME, "Volume dos efeitos", "Effects volume") \
    X(S_OPT_CRT_SOFT, "suave", "soft") \
    X(S_OPT_CRT_NORMAL, "normal", "normal") \
    X(S_OPT_CRT_STRONG, "forte", "strong") \
    X(S_OPT_SIZE, "Tamanho da letra e da janela", "Text and window size") \
    X(S_OPT_SIZE_AUTO, "automático", "automatic") \
    X(S_OPT_FULLSCREEN, "Tela cheia", "Fullscreen") \
    X(S_ON, "ligado", "on") \
    X(S_OFF, "desligado", "off") \
    X(S_SV_EMPTY, "espaço livre", "free slot") \
    X(S_SV_MISSIONS, "%d de %d etapas", "%d of %d stages") \
    X(S_SV_DETAIL, "%s · %dh%02d de jogo · fazenda: %d unidades", "%s · %dh%02d played · farm: %d units") \
    X(S_SV_DATE, "%d/%m/%Y %H:%M", "%Y-%m-%d %H:%M") \
    X(S_SV_HELP, "↑↓ escolhem  Enter joga  Del apaga  ESC volta", "↑↓ choose  Enter plays  Del deletes  ESC goes back") \
    X(S_SV_FULL, "Os 6 espaços estão ocupados. Apague um com Del para começar outro jogo.", \
                 "All 6 slots are taken. Delete one with Del to start another game.") \
    X(S_SV_CONFIRM, "Apagar \"%s\" para sempre? S apaga, qualquer outra tecla cancela.", \
                    "Delete \"%s\" forever? Y deletes, any other key cancels.") \
    X(S_SV_DELETED, "Save apagado.", "Save deleted.") \
    X(S_SV_FAILED, "Falha ao salvar. Confira o espaço livre e as permissões.", "Save failed. Check free space and permissions.") \
    X(S_SV_RECOVERED, "Save recuperado de uma cópia de segurança.", "Save recovered from a backup copy.") \
    X(S_SV_INCOMPATIBLE, "Save de uma versão mais nova do RatOS: protegido contra sobrescrita.", \
                         "Save from a newer RatOS version: protected from overwrite.") \
    X(S_SV_NEWER_TAG, "versão mais nova", "newer version") \
    X(S_SV_LEGACY, "Meu jogo", "My game") \
    X(S_NEW_ASK, "R-07: Squeak! A colônia tem 312 ratos. Como a gente chama quem opera a máquina?", \
                 "R-07: Squeak! The colony has 312 rats. What do we call whoever runs the machine?") \
    X(S_NEW_NAME, "Nome: ", "Name: ") \
    X(S_NEW_DEFAULT, "Rato 313", "Rat 313") \
    X(S_NEW_HINT, "Em branco, você será %s. Na mesa, digite estudio para começar a trilha.", \
                  "Leave it blank to be %s. At the desk, type studio to start the trail.") \
    X(S_NEW_HELP, "← → dificuldade  Enter começa  ESC volta", "← → difficulty  Enter starts  ESC goes back") \
    X(S_TU_TITLE, "R-07 · %d/%d", "R-07 · %d/%d") \
    X(S_TU_SKIP, "Ctrl+H esconde  Ctrl+Q sai", "Ctrl+H hides  Ctrl+Q leaves") \
    X(S_TU_UNFOLD, "Ctrl+H abre", "Ctrl+H opens") \
    X(S_TU_LEAVE, "Sair do tutorial e voltar à tela inicial? Dá para fazer de novo quando quiser.", \
                  "Leave the tutorial and go back to the title screen? You can take it again whenever you like.") \
    X(S_TU_LEAVE_ASK, "ENTER sai   ESC continua aqui", "ENTER leaves   ESC stays here") \
    X(S_TU_HOLDS, "No tutorial a trilha fica parada: siga o pedido de R-07. Ctrl+Q volta à tela inicial.", \
                  "In the tutorial the trail stands still: follow what R-07 asks. Ctrl+Q goes back to the title screen.") \
    X(S_TU_PASS, "Funcionou! À direita, por que funciona.", "It worked! On the right, why it works.") \
    X(S_TU_FIELD, "Campo vencido em %d turnos!", "Field won in %d turns!") \
    X(S_TT_TUTORIAL, "Tutorial (5 minutos)", "Tutorial (5 minutes)") \
    X(S_TT_FIRST, "Primeira vez aqui? O tutorial mostra o essencial.", "First time here? The tutorial shows the essentials.") \
    X(S_HB_TITLE, "MANUAL DO OPERADOR", "OPERATOR'S HANDBOOK") \
    X(S_HB_SEARCH, "buscar: ", "search: ") \
    X(S_HB_SEARCH_EMPTY, "digite para buscar", "type to search") \
    X(S_HB_NONE, "Nada com essa palavra. Tente outra, ou apague para ver tudo.", "Nothing with that word. Try another, or erase it to see everything.") \
    X(S_HB_HELP, "↑↓ página  PgUp/PgDn ou Alt+←→ ou roda rolam  digite para buscar  ESC fecha", \
                 "↑↓ page  PgUp/PgDn or Alt+←→ or wheel scroll  type to search  ESC closes") \
    X(S_HB_HINT, "Dica desta missão: %s", "Hint for this mission: %s") \
    X(S_AR_TITLE, "RATS: ARENA", "RATS: ARENA") \
    X(S_AR_WS_OPS, "F1 Operações", "F1 Operations") \
    X(S_AR_WS_CODE, "F2 Worktree", "F2 Worktree") \
    X(S_AR_WS_DIAG, "F3 RatMonitor", "F3 RatMonitor") \
    X(S_AR_WS_DOCS, "F4 Documentação", "F4 Docs") \
    X(S_AR_DIR_TRACE, "%s na linha %d. Teste d >= 0 antes de agir. F3 mostra a origem. %s", \
                      "%s on line %d. Check d >= 0 before acting. Trace it in F3. %s") \
    X(S_STUDIO_ALLOC, "3 inteiros ocupam 12 bytes na RatVM. Teste v != NULL antes de ler v[i].", \
                       "3 integers take 12 bytes in RatVM. Check v != NULL before reading v[i].") \
    X(S_STUDIO_READ, "ler() consome um valor. Guarde-o numa variável para usá-lo de novo.", \
                      "ler() consumes one value. Store it in a variable to use it again.") \
    X(S_STUDIO_PRINT, "Cada %d imprime um inteiro. printf(\"%d\", 3 + 2) mostra 5.", \
                       "Each %d prints an integer. printf(\"%d\", 3 + 2) prints 5.") \
    X(S_AR_BUDGET, "%s ocupa 1/1 ação. Linha %d ignorada. Use return ou else.", \
                   "%s uses 1/1 action. Line %d skipped. Use return or else.") \
    X(S_AR_NO_DIR, "-1 indica direção ausente. Confira o retorno e teste d >= 0.", \
                   "-1 means no direction. Check the return value and test d >= 0.") \
    X(S_AR_TRAFFIC, "Passagem bloqueada. F3 mostra quem ficou no caminho. Tente outro alvo ou espere.", \
                     "Path blocked. F3 shows who got in the way. Try another target or wait.") \
    X(S_AR_MISSED, "Tempo esgotado (%d/%d). D alterna a dica. F2 edita e F7 testa um turno.", \
                   "Time up (%d/%d). D toggles the hint. F2 edits and F7 tests one turn.") \
    X(S_AR_BEFORE_RESET, "Antes de restaurar a missão", "Before mission reset") \
    X(S_AR_RESET_FAIL, "Falha ao salvar. Missão mantida.", "Save failed. Mission kept.") \
    X(S_AR_RESET_DONE, "Código inicial restaurado. F2 abre bot.c.", "Starter restored. F2 opens bot.c.") \
    X(S_AR_RESET_VERSION, "Missão restaurada. Para recuperar seu projeto, digite restore %d no terminal.", \
                          "Mission reset. To recover your project, type restore %d in the terminal.") \
    X(S_AR_HELP_OPS, "Espaço turno  E ensaio  M modo  D dica  R restaurar código  Shift+R repetir  C trilha  F8 próxima", \
                     "Space turn  E rehearse  M mode  D hint  R reset code  Shift+R retry  C trail  F8 next") \
    X(S_AR_HELP_HAND, "Setas agem  Espaço espera  R recomeça  Tab rato  E termina o ensaio  F2 programa", \
                      "Arrows act  Space waits  R starts over  Tab rat  E ends the rehearsal  F2 program") \
    X(S_AR_HELP_TREE, "Enter abrir  N arquivo  D pasta  R renomear/mover  Del apagar  Ctrl+T editor  ESC sair", \
                      "Enter open  N file  D folder  R rename/move  Del delete  Ctrl+T editor  ESC leave") \
    X(S_AR_NO_WORD, "Sem resultados. Tente move, torre ou carga.", "No matches. Try move, tower or cargo.") \
    X(S_AR_HELP_DOCS, "Digite para buscar na API  ↑↓ página ou palavra  PgUp/PgDn rolar  ESC limpar ou sair", "Type to search the API  ↑↓ page or word  PgUp/PgDn scroll  ESC clear or leave") \
    X(S_AR_WIN_GOAL, "OBJETIVO · etapa %d/%d", "GOAL · stage %d/%d") \
    X(S_AR_HINT, "Dica: %s", "Hint: %s") \
    X(S_AR_API_USED, "3/5 Funções deste exercício:", "3/5 Functions of this exercise:") \
    X(S_AR_PROGRESS, "Feito %d/%d · turno %d/%d", "Done %d/%d · turn %d/%d") \
    X(S_AR_WIN_LENS, "CÓDIGO DE r%d · %s%s%s", "CODE OF r%d · %s%s%s") \
    X(S_AR_LENS_EMPTY, "Aperte Espaço: as linhas que o rato executar acendem aqui.", "Press Space: the lines the rat runs light up here.") \
    X(S_AR_LENS_IDLE, "O programa terminou sem pedir ação: o rato ficou parado.", "The program ended without asking for an action: the rat stood still.") \
    X(S_AR_WIN_HAND, "ENSAIO · você é r%d", "REHEARSAL · you are r%d") \
    X(S_AR_HAND_HELP, "Dirija com as setas. Chão: anda. Migalhas: pega. Ninho: entrega. Inseto: morde. Cada tecla vale um turno e mostra aqui a chamada em C.", \
                      "Drive with the arrows. Floor: walk. Crumbs: gather. Nest: deliver. Bug: bite. Each key takes a turn and shows its C call here.") \
    X(S_AR_HAND_THIS, "o que a sua tecla escreveria no programa", "what your key would write in the program") \
    X(S_AR_HAND_ON, "Ensaio: não vale vitória, vale aprender o caminho.", "Rehearsal: it does not count as a win, it teaches the way.") \
    X(S_AR_HAND_OFF, "Fim do ensaio. Agora quem dirige é o programa.", "Rehearsal over. Now the program drives.") \
    X(S_AR_HAND_WON, "Você chegou lá na mão. Agora ensine o programa: F2.", "You got there by hand. Now teach the program: F2.") \
    X(S_AR_HAND_LOST, "O ensaio acabou sem chegar lá. Uma seta começa outro.", "The rehearsal ended before the goal. An arrow starts another.") \
    X(S_AR_REFUSED, "Recusado: %s.", "Refused: %s.") \
    X(S_AR_STOOD, "Ficou parado.", "Stood still.") \
    X(S_AR_STORY, "Turno %d: %s, em %s. %s", "Turn %d: %s, at %s. %s") \
    X(S_AR_STORY_HAND, "Turno %d: %s. %s", "Turn %d: %s. %s") \
    X(S_AR_LESSON_BUILD, "Build %d pronta, partida do começo. F7 anda um turno.", "Build %d ready, match from the start. F7 plays a turn.") \
    X(S_AR_WON_NEXT, "Campo vencido em %d turnos! F8 segue a trilha: %s.", "Field won in %d turns! F8 follows the trail: %s.") \
    X(S_BT_TITLE, "BATALHA DE COLÔNIAS", "COLONY BATTLE") \
    X(S_BT_INTRO, "Duas colônias no mesmo mapa espelhado, cada uma com o seu programa. A run é onde se escreve código do começo ao fim; o modo livre, onde se testa um programa pronto.", \
                  "Two colonies on the same mirrored map, each with its own program. A run is where you write code from start to end; free mode, where you test a finished program.") \
    X(S_BT_LEGEND, "♦ bytes  ♣ madeira  ▓ pedra  ≡ sucata", "♦ bytes  ♣ wood  ▓ stone  ≡ scrap") \
    X(S_BT_SIZE, "Mapa", "Map") \
    X(S_BT_TERRAIN, "Terreno", "Terrain") \
    X(S_BT_FOE, "Adversário", "Opponent") \
    X(S_BT_MODE, "Partida", "Match") \
    X(S_BT_SINGLE, "avulsa", "on its own") \
    X(S_BT_CONQUEST, "conquista", "conquest") \
    X(S_BT_ALLY, "Aliado", "Ally") \
    X(S_BT_NOBODY, "ninguém", "nobody") \
    X(S_BT_ALLY_RAT, "(do aliado)", "(the ally's)") \
    X(S_BT_ALLY_BROKEN, "O programa do aliado não compila. Escolha outro.", "The ally's program does not build. Choose another.") \
    X(S_BT_NOTE_MODE, "Avulsa: você escolhe tudo. Conquista: oito setores em fila, e a colônia leva adiante o que pesquisou.", \
                      "On its own: you choose everything. Conquest: eight sectors in a row, and the colony takes along what it researched.") \
    X(S_BT_NOTE_ALLY, "Dois programas na mesma colônia: um rato para cada um, e on_colony_turn em turnos alternados. Combinem pelo quadro: share() e shared().", \
                      "Two programs in one colony: a rat for each, and on_colony_turn every other turn. Agree on the board: share() and shared().") \
    X(S_CQ_STATE, "Setor %d de %d: %s. Contra %s, que traz %d byte(s) a mais e %d pesquisa(s).", \
                  "Sector %d of %d: %s. Against %s, which brings %d more byte(s) and %d technology(ies).") \
    X(S_CQ_CARRY, "A sua colônia leva %d byte(s) e %d pesquisa(s). %d batalha(s), %d vitória(s).", \
                  "Your colony takes %d byte(s) and %d technology(ies). %d battle(s), %d won.") \
    X(S_CQ_WON, "%s conquistado, %d a %d. A colônia leva %d byte(s). Espaço vai ao próximo setor.", \
                "%s conquered, %d to %d. The colony takes %d byte(s). Space goes to the next sector.") \
    X(S_CQ_ALL, "%s conquistado, %d a %d. A casa inteira é da sua colônia, com %d byte(s) de sobra.", \
                "%s conquered, %d to %d. The whole house is your colony's, with %d byte(s) to spare.") \
    X(S_CQ_LOST, "%s resistiu, %d a %d, e gastou parte do que tinha: agora traz %d byte(s) a mais. Espaço tenta de novo.", \
                 "%s held out, %d to %d, and spent some of what it had: it now brings %d more byte(s). Space tries again.") \
    X(S_CQ_LOST_PURIST, "%s resistiu, %d a %d, e ainda traz %d byte(s) a mais. Nada do que é seu se perdeu. Espaço tenta de novo.", \
                        "%s held out, %d to %d, and still brings %d more byte(s). Nothing of yours is lost. Space tries again.") \
    X(S_BT_VERSION, "Sua versão %d: %s", "Your version %d: %s") \
    X(S_BT_KEPT_NOTE, "%d a %d contra %s", "%d to %d against %s") \
    X(S_BT_BEAT_VERSION, "%d a %d contra a sua versão %d: a mudança valeu a pena neste mapa. No terminal, diff %d mostra qual foi.", \
                         "%d to %d against your version %d: the change was worth it on this map. In the terminal, diff %d shows it.") \
    X(S_BT_LOST_VERSION, "%d a %d: a sua versão %d ainda joga melhor aqui. No terminal, diff %d compara e restore %d a traz de volta.", \
                         "%d to %d: your version %d still plays better here. In the terminal, diff %d compares and restore %d brings it back.") \
    X(S_BN_TITLE, "BANCADA · contra %s · mapa de %d", "BENCH · against %s · %d-cell map") \
    X(S_BN_FIRST, "código inicial", "starter code") \
    X(S_BN_BROKEN, "O programa com que comparar não compila. ← → escolhem outro.", "The program to compare with does not build. ← → choose another.") \
    X(S_BN_MAPS, "MAPAS · %d de %d", "MAPS · %d of %d") \
    X(S_BN_MAPS_HEAD, "    seed   agora   outro     diferença", "    seed     now   other    difference") \
    X(S_BN_NOW, "agora", "now") \
    X(S_BN_OTHER, "outro", "other") \
    X(S_BN_WINS, "vitórias", "wins") \
    X(S_BN_MEAN, "vantagem média", "average lead") \
    X(S_BN_MIDDLE, "vantagem do meio", "middle lead") \
    X(S_BN_WORST, "no pior mapa", "on the worst map") \
    X(S_BN_BEST, "no melhor mapa", "on the best map") \
    X(S_BN_WASTED, "turnos perdidos", "lost turns") \
    X(S_BN_COST, "passos/unidade", "steps/unit") \
    X(S_BN_FALLEN, "ratos perdidos", "rats lost") \
    X(S_BN_FAULTS, "falhas do programa", "program faults") \
    X(S_BN_CURVES, "VANTAGEM, TURNO A TURNO · seed %u", "LEAD, TURN BY TURN · seed %u") \
    X(S_BN_PART, "O placar se separa no turno %d, de %d.", "The scores part at turn %d, of %d.") \
    X(S_BN_NO_PART, "Neste mapa o placar é igual do começo ao fim.", "On this map the score is the same from start to end.") \
    X(S_BN_PLAYING, "Jogando o mapa %d de %d...", "Playing map %d of %d...") \
    X(S_BN_SAME, "Dão o mesmo placar nos %d mapas. Ou o código é o mesmo, ou a mudança nunca entra em jogo.", \
      "They score the same on all %d maps. Either the code is the same, or the change never comes into play.") \
    X(S_BN_BETTER, "O código de agora é melhor aqui: foi mais longe em %d de %d mapas. Por sorte, isso sairia em até %d de cada 100 comparações.", \
      "The code as it is now is better here: it went further on %d of %d maps. By luck, that would come up in at most %d of 100 comparisons.") \
    X(S_BN_WORSE, "O outro é melhor aqui: foi mais longe em %d de %d mapas. Por sorte, isso sairia em até %d de cada 100 comparações.", \
      "The other one is better here: it went further on %d of %d maps. By luck, that would come up in at most %d of 100 comparisons.") \
    X(S_BN_UNSURE, "Não dá para dizer: agora foi mais longe em %d de %d mapas, e a sorte sozinha faz isso em até %d de 100 comparações. + joga mais mapas.", \
      "Too close to call: now went further on %d of %d maps, and luck alone does that in up to %d of 100 comparisons. + plays more maps.") \
    X(S_BN_HELP, "← → comparar com  + - mapas  ↑ ↓ mapa  Enter joga neste mapa  ESC volta", "← → compare with  + - maps  ↑ ↓ map  Enter plays this map  ESC goes back") \
    X(S_HI_TITLE, "ÚLTIMAS PARTIDAS", "LAST MATCHES") \
    X(S_HI_HEAD, "partida  contra     mapa placar turno perda custo vers", "match    against    map   score turns  lost  cost  ver") \
    X(S_HI_FREE, "livre", "free") \
    X(S_HI_NONE, "Nenhuma batalha terminada ainda neste save.", "No battle has ended in this save yet.") \
    X(S_HI_TREND, "Perdas nas últimas %d: %d%%. Nas anteriores: %d%%.", "Lost in the last %d: %d%%. In those before: %d%%.") \
    X(S_LG_MINE, "VOCÊ CONTRA VOCÊ", "YOU AGAINST YOU") \
    X(S_LG_NO_VERSIONS, "Ainda não há versões diferentes do código de agora. Cada batalha terminada guarda uma, e o comando commit, no terminal, também.", \
                        "There are no versions other than the code as it is now. Every finished battle keeps one, and so does commit, in the terminal.") \
    X(S_LG_MINE_TOTAL, "O código de agora vence %d de %d versões. Mesmo mapa, sem deslizes. V volta.", \
                       "The code as it is now beats %d of %d versions. The same map, no slips. V goes back.") \
    X(S_LG_TITLE, "LIGA", "LEAGUE") \
    X(S_LG_HEAD, "adversário            você rival turno  custo", "opponent               you rival turns   cost") \
    X(S_LG_PLAYING, "jogando...", "playing...") \
    X(S_LG_WAITING, "na fila", "waiting") \
    X(S_LG_BROKEN, "não compila", "does not build") \
    X(S_LG_TOTAL, "%d vitória(s) em %d. Mesmo mapa para todos. L volta.", "%d win(s) in %d. The same map for everyone. L goes back.") \
    X(S_LG_NO_BUILD, "O seu programa não compila: F2 e F6 mostram onde.", "Your program does not build: F2 and F6 show where.") \
    X(S_BT_FAULTS, "Falhas", "Faults") \
    X(S_BT_SEED, "Seed", "Seed") \
    X(S_BT_PLAIN, "campo", "plain") \
    X(S_BT_CAVES, "cavernas", "caves") \
    X(S_BT_RUINS, "ruínas", "ruins") \
    X(S_BT_FAULTS_ON, "ferem a colônia", "hurt the colony") \
    X(S_BT_FAULTS_OFF, "só param o rato", "only stop the rat") \
    X(S_BT_CHAMPION, "Seu campeão", "Your champion") \
    X(S_BT_SAVE, "Jogo de %s", "%s's game") \
    X(S_BT_NOTE_SIZE, "12: partida rápida. 32: logística e instalações. 64: muitos ratos, e cada passo do programa conta.", \
                      "12: a quick match. 32: logistics and buildings. 64: many rats, and every step of the program counts.") \
    X(S_BT_NOTE_TERRAIN, "Campo tem muros curtos; cavernas têm gargantas; ruínas têm salas e portas.", \
                         "Plains have short walls; caves have narrow throats; ruins have rooms and doors.") \
    X(S_BT_NOTE_FOE, "O seu campeão, uma versão anterior do seu código, ou a colônia de outro jogo salvo: código contra código, sem deslizes nem vantagem.", \
                     "Your champion, an earlier version of your code, or the colony of another saved game: code against code, with no slips and no head start.") \
    X(S_BT_NOTE_FAULTS, "Laço sem fim trava o rato. Escrita fora do limite corrompe uma célula. Usar memória liberada quebra instalações. Vazamento tira passos de todos. Engenheiros consertam com repair().", \
                        "An endless loop hangs the rat. An out-of-bounds write corrupts a cell. Using freed memory breaks buildings. A leak takes steps from everyone. Engineers mend with repair().") \
    X(S_BT_NOTE_SEED, "A mesma seed faz o mesmo mapa. Troque para ver se o seu programa vale em qualquer lugar.", \
                      "The same seed makes the same map. Change it to see whether your program holds anywhere.") \
    X(S_BT_RECORD, "Vitórias: %d. Maior vantagem: %d. Menor custo: %s passos/unid.", "Wins: %d. Best lead: %d. Lowest cost: %s steps/unit.") \
    X(S_BT_NO_RECORD, "Você ainda não venceu esta colônia neste tamanho.", "You have not beaten this colony at this size yet.") \
    X(S_BT_HELP, "↑ ↓ escolhem  ← → mudam  Enter começa  C bancada  L liga  V contra as suas versões  ESC volta", "↑ ↓ choose  ← → change  Enter starts  C bench  L league  V against your versions  ESC goes back") \
    X(S_BT_STARTED, "R-07: %s está do outro lado. F2 abre o programa; Espaço anda um turno.", "R-07: %s is across the map. F2 opens the program; Space plays a turn.") \
    X(S_BT_FOE_BROKEN, "O programa do adversário não compila. Escolha outro.", "The opponent's program does not build. Choose another.") \
    X(S_BT_WON, "Vitória por %d a %d. O código do rival está em rivais/, no F2. B monta a próxima.", "Victory, %d to %d. The rival's code is in rivais/, in F2. B sets up the next one.") \
    X(S_BT_WON_BEST, "Vitória com recorde, %d a %d. O código do rival está em rivais/, no F2. B: a próxima.", "A record victory, %d to %d. The rival's code is in rivais/, in F2. B: the next one.") \
    X(S_BT_LOST, "R-07: %d a %d. Compare as colunas, mude uma coisa e tente de novo com Espaço.", "R-07: %d to %d. Compare the columns, change one thing and try again with Space.") \
    X(S_BT_WIN_STATE, "BATALHA · turno %d/%d", "BATTLE · turn %d/%d") \
    X(S_BT_STATE_1, "Bytes %d · madeira %d · pedra %d · sucata %d · vale %d · ninho %d/%d", "Bytes %d · wood %d · stone %d · scrap %d · worth %d · nest %d/%d") \
    X(S_BT_STATE_2, "Ratos %d/%d · manutenção %d/%d turnos · passos %d · dívida %d%%", "Rats %d/%d · upkeep %d/%d turns · steps %d · debt %d%%") \
    X(S_ST_MONUMENT, "seu monumento vence em %d", "your monument wins in %d") \
    X(S_ST_FOE_MONUMENT, "MONUMENTO RIVAL: vence em %d", "RIVAL MONUMENT: wins in %d") \
    X(S_ST_JOB, "bancada: %s, pilha %s, falta %d", "bench: %s, pile %s, %d left") \
    X(S_ST_IDLE, "oficina parada: craft()", "workshop idle: craft()") \
    X(S_ST_MASTERED, "peças finas %d/%d", "fine pieces %d/%d") \
    X(S_ST_WEARS, "veste: %s +%d", "wears: %s +%d") \
    X(S_ST_HEALTH, "%s %d · vida %d/%d", "%s %d · health %d/%d") \
    X(S_ST_LOAD, "carga %d/%d %s", "cargo %d/%d %s") \
    X(S_ST_BREATH, "fôlego %d/%d", "breath %d/%d") \
    X(S_ST_SMALL, "madeira %d pedra %d suc. %d", "wood %d stone %d scrap %d") \
    X(S_BT_FOE_SEEN, "Contra %s · ninho rival %d/%d", "Against %s · rival nest %d/%d") \
    X(S_BT_FOE_HIDDEN, "Contra %s · ninho fora da vista", "Against %s · nest out of sight") \
    X(S_BT_SMALL_TITLE, "TURNO %d/%d", "TURN %d/%d") \
    X(S_BT_SMALL_1, "%d bytes · vale %d", "%d bytes · worth %d") \
    X(S_BT_SMALL_2, "ninho %d/%d · ratos %d/%d", "nest %d/%d · rats %d/%d") \
    X(S_BT_SMALL_3, "manutenção %d · dívida %d%%", "upkeep %d · debt %d%%") \
    X(S_BT_WORKS, "Obras:", "Works:") \
    X(S_BT_COLONY_FAILED, "on_colony_turn falhou na linha %d: %s", "on_colony_turn failed at line %d: %s") \
    X(S_BT_REPLAY, "Revendo o turno %d de %d. F2 muda o código sem sair daqui; H volta ao presente.", \
                   "Looking back at turn %d of %d. F2 changes the code from here; H goes back to the present.") \
    X(S_IMPORT_TITLE, "REPLAY IMPORTADO · turno %d/%d · %d t/s · bytes %d x %d", "IMPORTED REPLAY · turn %d/%d · %d t/s · bytes %d vs %d") \
    X(S_IMPORT_KEYS, "← → turno  PgUp/PgDn 10  Home/End  Espaço roda/pausa  +/- ritmo  Esc volta à partida", "← → turn  PgUp/PgDn 10  Home/End  Space play/pause  +/- speed  Esc back to match") \
    X(S_IMPORT_FAIL, "Replay ausente, incompleto ou incompatível. Confira replay.txt na pasta do save.", "Missing, incomplete or incompatible replay. Check replay.txt in the save folder.") \
    X(S_EXPORT_WAIT, "Termine uma partida fora do ensaio para exportar.", "Finish a match outside rehearsal to export.") \
    X(S_EXPORT_OK, "Replay salvo em replay.txt na pasta do save.", "Exported replay.txt in the save folder.") \
    X(S_EXPORT_FAIL, "Falha ao salvar replay.txt. Confira o save e o espaço livre.", "Could not write replay.txt. Check the save and free space.") \
    X(S_RW_HELP, "← → turno  ↑ ↓ momento  PgUp/PgDn 10  Espaço roda  Tab rato  F3 linhas  R retoma a rodada  H sai", \
                 "← → turn  ↑ ↓ moment  PgUp/PgDn 10  Space plays  Tab rat  F3 lines  R retakes the round  H leaves") \
    X(S_RW_HELP_FIELD, "← → turno  ↑ ↓ momento  PgUp/PgDn 10  Home/End  Espaço roda  Tab rato  F3 linhas  H sai", \
                       "← → turn  ↑ ↓ moment  PgUp/PgDn 10  Home/End  Space plays  Tab rat  F3 lines  H leaves") \
    X(S_RW_TITLE, "REPLAY · turno %d de %d · rodada %d: %s", "REPLAY · turn %d of %d · round %d: %s") \
    X(S_RW_NO_CURVE, "A curva contra a rival aparece quando a batalha termina: até lá, ninguém sabe quanto ela vale.", \
                     "The curve against the rival shows when the battle ends: until then nobody knows what it is worth.") \
    X(S_RW_SCORE, "Você %d · rival %d · diferença %+d   %s", "You %d · rival %d · difference %+d   %s") \
    X(S_RW_TURNING, "Aqui a rival passou e não foi mais alcançada.", "Here the rival passed and was never caught.") \
    X(S_RW_FAULT, "O seu programa quebrou.", "Your program broke.") \
    X(S_RW_RUIN, "Uma obra sua caiu.", "A work of yours fell.") \
    X(S_RW_LOSS, "Um rato seu caiu.", "A rat of yours fell.") \
    X(S_RW_HEAT, "Um rato pensou demais e parou.", "A rat thought too hard and stopped.") \
    X(S_RW_ROUND, "O mapa virou.", "The map turned.") \
    X(S_RW_REASON, "Turnos %d a %d: %+d. %s", "Turns %d to %d: %+d. %s") \
    X(S_WHY_EVEN, "As duas colônias andaram juntas.", "Both colonies kept pace.") \
    X(S_WHY_FAULTS, "O programa quebrou %d vez(es), o dela %d: F3 mostra a linha.", "The program broke %d time(s), theirs %d: F3 shows the line.") \
    X(S_WHY_LOSSES, "Você perdeu %d rato(s) e ela %d: recue, abrigue ou lute em grupo.", "You lost %d rat(s) and they lost %d: retreat, shelter or fight together.") \
    X(S_WHY_PRODUCED, "As suas fazendas deram %d byte(s) e as dela %d: faltou obra, ou a estação não deixou.", \
                      "Your farms gave %d byte(s) and theirs %d: works were missing, or the season did not allow them.") \
    X(S_WHY_GATHERED, "Você coletou %d unidade(s) e ela %d: caminho longo, ou ratos sem o que fazer.", \
                      "You gathered %d unit(s) and they gathered %d: long ways, or rats with nothing to do.") \
    X(S_WHY_WASTED, "%d ação(ões) perdida(s), as dela %d: recusas, trombadas e cabeça quente.", "%d action(s) wasted, theirs %d: refusals, bumps and hot heads.") \
    X(S_WHY_FAULTS_OK, "O programa dela quebrou mais: %d a %d.", "Their program broke more: %d to %d.") \
    X(S_WHY_LOSSES_OK, "Você perdeu %d rato(s) e ela %d.", "You lost %d rat(s) and they lost %d.") \
    X(S_WHY_PRODUCED_OK, "As suas fazendas deram %d byte(s) e as dela %d.", "Your farms gave %d byte(s) and theirs %d.") \
    X(S_WHY_GATHERED_OK, "Você coletou %d unidade(s) e ela %d.", "You gathered %d unit(s) and they gathered %d.") \
    X(S_WHY_WASTED_OK, "Você perdeu %d ação(ões) e ela %d.", "You wasted %d action(s) and they wasted %d.") \
    X(S_RW_TAKEN, "De volta ao turno %d, com o código de agora. Ainda vale: restam %d retomada(s).", \
                  "Back at turn %d, with the code as it is now. It still counts: %d retake(s) left.") \
    X(S_RW_PRACTICE, "De volta ao turno %d, como treino: o resultado não será registrado.", "Back at turn %d, as practice: the result will not be recorded.") \
    X(S_RW_PRACTICE_WON, "Treino vencido, %d a %d. Espaço começa uma batalha que vale.", "Practice won, %d to %d. Space starts a battle that counts.") \
    X(S_RW_PRACTICE_LOST, "Treino perdido, %d a %d. H mostra onde; Espaço começa de novo.", "Practice lost, %d to %d. H shows where; Space starts again.") \
    X(S_BT_NO_REPLAY, "Ainda não há turnos para rever.", "There are no turns to look back at yet.") \
    X(S_BT_HELP_OPS, "Espaço turno  M modo  +/- ritmo  Z zoom  F10 mapa  V visão  Tab rato  H replay  B batalha", \
                     "Space turn  M mode  +/- pace  Z zoom  F10 map  V view  Tab rat  H replay  B battle") \
    X(S_RP_WIN, "VITÓRIA", "VICTORY") \
    X(S_RP_LOSS, "DERROTA", "DEFEAT") \
    X(S_RP_DRAW, "EMPATE", "DRAW") \
    X(S_RP_RESULT, "%s   %d x %d   |   %s   |   turno %d", "%s   %d vs %d   |   %s   |   turn %d") \
    X(S_RP_WORKS, "Obras %d   Reparos %d   Reforços %d   Obras perdidas %d", "Built %d   Repairs %d   Reinforced %d   Buildings lost %d") \
    X(S_RP_MOMENT, "Destaque T%d", "Highlight T%d") \
    X(S_RP_REVIEW, "H replay   F2 código   F9 manual", "H replay   F2 code   F9 handbook") \
    X(S_RP_TITLE, "RELATÓRIO DA BATALHA", "BATTLE REPORT") \
    X(S_RP_YOU, "você", "you") \
    X(S_RP_RIVAL, "rival", "rival") \
    X(S_RP_BEFORE, "antes", "before") \
    X(S_RP_SCORE, "Valor da colônia", "Worth") \
    X(S_RP_GATHERED, "Unidades coletadas", "Units gathered") \
    X(S_RP_PRODUCED, "Bytes produzidos", "Bytes produced") \
    X(S_RP_SPENT, "Bytes gastos", "Bytes spent") \
    X(S_RP_BEATEN, "Inimigos caídos", "Enemies beaten") \
    X(S_RP_LOST, "Ratos perdidos", "Rats lost") \
    X(S_RP_WALKED, "Passos andados", "Cells walked") \
    X(S_RP_WASTED, "Ações perdidas", "Wasted actions") \
    X(S_RP_HAULED, "Material colhido", "Materials") \
    X(S_RP_FINE, "Peças finas", "Fine pieces") \
    X(S_RP_TIP_MONUMENT, "A rival venceu pelo monumento. Quando rival_monument() responder um número, mande soldados a monument_x(), monument_y().", \
                         "The rival won by its monument. When rival_monument() answers a number, send soldiers to monument_x(), monument_y().") \
    X(S_RP_TIP_KNOWLEDGE, "A rival venceu pelo saber: pesquisou tudo e fez três tipos de peça fina. Derrubar o laboratório ou a oficina a atrasa.", \
                          "The rival won by knowledge: it researched everything and made three sorts of fine piece. Breaking its lab or workshop slows it down.") \
    X(S_RP_TIP_DRAW, "Valor igual. No replay, compare os últimos turnos e tente converter uma ordem recusada em uma entrega.", \
                     "Equal worth. Compare the last turns in replay and try turning a refused order into a delivery.") \
    X(S_RP_TIP_UNIT, "A colônia ficou sem ratos. Reveja a última perda e deixe uma reserva para recrutar antes do combate.", \
                     "The colony ran out of rats. Review the last loss and keep a reserve to recruit before combat.") \
    X(S_RP_TIP_FORCE, "O ninho caiu. Uma torre perto dele, um soldado em casa e repair() compram o tempo que faltou.", \
                      "The nest fell. A tower near it, a soldier at home and repair() buy the time that was missing.") \
    X(S_RP_TIP_HAULED, "A rival juntou mais material. cost(obra, WOOD) diz o que falta, e nearest_x(GROVE), onde há.", \
                       "The rival gathered more materials. cost(work, WOOD) says what is missing, and nearest_x(GROVE), where it is.") \
    X(S_RP_HEAT, "Superaqueceu", "Overheated") \
    X(S_RP_TIP_HEAT, "Ratos parados de cabeça quente: guarde em shared o que uma varredura achou, em vez de varrer todo turno.", \
      "Rats stopped with hot heads: keep in shared what a scan found, instead of scanning every turn.") \
    X(S_RP_FAULTS, "Falhas", "Faults") \
    X(S_RP_COST, "Passos VM/unid.", "VM steps/unit") \
    X(S_RP_TIP_FAULTS, "Comece pelas falhas: o F3 mostra a linha de cada uma.", "Start with the faults: F3 shows the line of each one.") \
    X(S_RP_TIP_REFUSED, "Muitas ações recusadas: teste a célula antes de agir.", "Many refused actions: test the cell before acting.") \
    X(S_RP_TIP_BLOCKED, "Os ratos se atrapalham: dê a cada um um alvo, com share() e my_id().", "The rats get in each other's way: give each a target, with share() and my_id().") \
    X(S_RP_TIP_IDLE, "Sobraram bytes no ninho, e parados valem metade: gaste em ratos, fazendas e pesquisas.", \
                     "Bytes were left in the nest, and idle they are worth half: spend them on rats, farms and research.") \
    X(S_RP_TIP_FARMS, "A rival produziu bem mais: experimente fazendas mais cedo.", "The rival produced far more: try farms earlier.") \
    X(S_RP_TIP_LOSSES, "Ratos demais caíram: torres, ou recuar quando a vida baixa.", "Too many rats fell: towers, or falling back when health is low.") \
    X(S_RP_TIP_COST, "Guarde alvos para reduzir os passos da VM por unidade coletada ou produzida.", "Remember targets to reduce VM steps per unit gathered or produced.") \
    X(S_AR_VIEW_THREAT, "ameaças à vista", "threats in sight") \
    X(S_AR_VIEW_HEALTH, "vida e obras", "health and works") \
    X(S_AR_WIN_MINIMAP, "MAPA INTEIRO", "WHOLE MAP") \
    X(S_AR_TILE_BUILDING, "%s N%d %dPV %d%% %s", "%s L%d %dHP %d%% %s") \
    X(S_AR_TILE_SITE, "%s em obras · falta %d", "%s being built · %d left") \
    X(S_AR_TILE_BUILDING_FAR, "uma instalação", "a building") \
    X(S_AR_TILE_CORRUPT, "célula corrompida · falta limpar %d", "corrupted cell · %d to clean") \
    X(S_AR_TILE_RIVAL_NEST, "ninho rival", "rival nest") \
    X(S_UNIT_COLONY, "a colônia", "the colony") \
    X(S_AR_VIEW_MAP, "mapa", "map") \
    X(S_AR_VIEW_API, "o que o código vê: look()", "what the code sees: look()") \
    X(S_AR_VIEW_RES, "bytes nos depósitos", "bytes in deposits") \
    X(S_AR_WIN_CELL, "CÉLULA", "CELL") \
    X(S_AR_WIN_CONTROL, "CONTROLE", "CONTROL") \
    X(S_AR_WIN_COLONY, "COLÔNIA · ratos de pé: %d", "COLONY · rats standing: %d") \
    X(S_AR_WIN_EVENTS, "ACONTECIMENTOS", "EVENTS") \
    X(S_AR_MODE_MANUAL, "manual: Espaço resolve um turno", "manual: Space resolves one turn") \
    X(S_AR_MODE_SEMI, "semiauto: para em", "semi-auto: stops at") \
    X(S_AR_MODE_SEMI_ROUNDS, "semiauto: rodada e", "semi-auto: round and") \
    X(S_AR_MODE_AUTO, "autônomo: vai até o fim da partida", "autonomous: runs to the end of the match") \
    X(S_AR_RUNNING, "rodando · %d turno(s)/s", "running · %d turn(s)/s") \
    X(S_AR_PAUSED, "parado · %d turno(s)/s", "paused · %d turn(s)/s") \
    X(S_AR_BUILD_NONE, "não compilado (F5)", "not built (F5)") \
    X(S_VM_BUILD, "RatVM executa parte de C17. GCC não é chamado.", "RatVM runs a C17 subset. GCC is not invoked.") \
    X(S_AR_BUILD_OK, "Build %d ok · %d arquivo(s) · %d aviso(s)", "Build %d ok · %d file(s) · %d warning(s)") \
    X(S_AR_BUILD_FAIL, "build com erro: F2, F6", "build failed: F2, F6") \
    X(S_AR_BUILD_SHORT, "build %d ok · %d aviso(s)", "build %d ok · %d warning(s)") \
    X(S_AR_TILE_UNKNOWN, "nunca visto", "never seen") \
    X(S_AR_TILE_FLOOR, "chão", "floor") \
    X(S_AR_TILE_WALL, "parede", "wall") \
    X(S_AR_TILE_CRUMBS, "migalhas: %d byte(s)", "crumbs: %d byte(s)") \
    X(S_AR_TILE_GROVE, "bosque: %d de madeira", "grove: %d of wood") \
    X(S_AR_TILE_HEAP, "monte: %d de sucata", "heap: %d of scrap") \
    X(S_AR_TILE_NEST, "ninho com %d byte(s)", "nest with %d byte(s)") \
    X(S_AR_TILE_FIND, "no chão: %s (+%d)", "on the ground: %s (+%d)") \
    X(S_AR_CELL_POS, "(%d,%d)  look(%d, %d) = %d", "(%d,%d)  look(%d, %d) = %d") \
    X(S_AR_UNIT_LINE, "%s vida %d/%d carga %d/%d", "%s health %d/%d cargo %d/%d") \
    X(S_AR_NOBODY, "ninguém aqui", "nobody here") \
    X(S_AR_HIDDEN, "fora da vista: o código não sabe", "out of sight: the code does not know") \
    X(S_AR_COL_HEAT, "calor", "heat") \
    X(S_AR_COL_HEADER, "rato   vida  carga  pos      última ação            passos", \
                       "rat    hp    cargo  pos      last action            steps") \
    X(S_AR_FALLEN, "caído", "fallen") \
    X(S_AR_WHY_DAMAGE, "um rato foi mordido", "a rat was bitten") \
    X(S_AR_WHY_ENEMY, "um inimigo apareceu", "an enemy came into view") \
    X(S_AR_WHY_ERROR, "um programa falhou", "a program failed") \
    X(S_AR_WHY_END, "a partida terminou", "the match ended") \
    X(S_AR_WHY_REFUSED, "uma ação foi recusada", "an action was refused") \
    X(S_AR_WHY_DEPLETED, "um depósito acabou", "a deposit ran out") \
    X(S_AR_WHY_DELIVERED, "chegaram bytes ao ninho", "bytes reached the nest") \
    X(S_AR_STOP_ERROR, "erro", "error") \
    X(S_AR_STOP_DAMAGE, "dano", "bite") \
    X(S_AR_STOP_ENEMY, "inimigo", "enemy") \
    X(S_AR_STOP_REFUSED, "recusa", "refusal") \
    X(S_AR_STOP_DEPLETED, "vazio", "empty") \
    X(S_AR_STOP_DELIVERED, "ninho", "nest") \
    X(S_AR_BREAK, "Turno %d: %s:%d, rato %d. Variáveis: %s. F3 mostra esse passo.", "Turn %d: %s:%d, rat %d. Variables: %s. F3 shows that step.") \
    X(S_AR_BREAK_FAR, "Turno %d: %s:%d, rato %d. Variáveis: %s", "Turn %d: %s:%d, rat %d. Variables: %s") \
    X(S_AR_BREAKS_FULL, "Só cabem %d pontos de parada. Ctrl+B numa linha marcada a desmarca.", \
                        "Only %d breakpoints fit. Ctrl+B on a marked line clears it.") \
    X(S_WC_BAD_DIR, "Direção que não existe", "No such direction") \
    X(S_WC_WALL, "Parede no caminho", "A wall in the way") \
    X(S_WC_EDGE, "Fora do mapa", "Off the map") \
    X(S_WC_INTO_THING, "Obra ou depósito à frente", "A work or a deposit ahead") \
    X(S_WC_NOT_DEPOSIT, "Nada para colher ali", "Nothing to gather there") \
    X(S_WC_NOT_NEST, "O ninho não era ali", "The nest was not there") \
    X(S_WC_NO_TARGET, "Ninguém para morder", "Nobody to bite") \
    X(S_WC_FRIENDLY, "Mordida em amigo", "Biting a friend") \
    X(S_WC_OCCUPIED, "Sem lugar para a obra", "No room for the work") \
    X(S_WC_NOTHING_BROKEN, "Nada para consertar", "Nothing to mend") \
    X(S_WC_NO_WALL, "Nada para cavar", "Nothing to dig") \
    X(S_WC_NOT_YOURS, "Nada seu para desmontar", "Nothing of yours there") \
    X(S_WC_NO_MARK, "Nenhuma marca ali", "No mark there") \
    X(S_WC_BARE, "Entregar sem vestir nada", "Handing over nothing") \
    X(S_WC_NOBODY_THERE, "Ninguém ali para receber", "Nobody there to take it") \
    X(S_WC_NO_TRAP, "Desarmar sem armadilha", "Disarming no known trap") \
    X(S_WC_INTERRUPTED, "Ação interrompida", "Action interrupted") \
    X(S_WC_WOOD, "Falta madeira", "Missing wood") \
    X(S_WC_STONE, "Falta pedra", "Missing stone") \
    X(S_WC_NEEDS_FULL, "Obra incompleta ou ferida", "Unfinished or damaged") \
    X(S_WC_REINFORCED, "Já reforçada", "Already reinforced") \
    X(S_WC_TRAPS_MAX, "Armadilhas demais", "Too many traps") \
    X(S_WC_CARGO_FULL, "Carga já cheia", "Load already full") \
    X(S_WC_CARGO_EMPTY, "Nada para entregar", "Nothing to deliver") \
    X(S_WC_MIXED, "Outro material na carga", "Another material on board") \
    X(S_WC_TIRED, "Sem fôlego", "Out of breath") \
    X(S_WC_POOR, "Faltou com que pagar", "Not enough to pay") \
    X(S_WC_CROWDED, "Colônia cheia", "The colony is full") \
    X(S_WC_NO_ITEM, "Peça em falta", "No such item in stock") \
    X(S_WC_CLASS, "Esta classe não faz isso", "Not a job for this class") \
    X(S_WC_STUNNED, "Parado à força", "Forced to stop") \
    X(S_WC_SPELL, "O feitiço não deixou", "The spell forbids it") \
    X(S_WC_RESTING, "Rato parado no caminho", "A rat resting in the way") \
    X(S_WC_WORKING, "Rato trabalhando à frente", "A rat at work ahead") \
    X(S_WC_QUEUE, "Fila: o da frente parou", "A queue that stopped") \
    X(S_WC_FOE, "Inimigo no caminho", "An enemy in the way") \
    X(S_WC_RACE, "Disputa: outro entrou", "Contest: another got in") \
    X(S_WC_SWAP, "Frente a frente", "Face to face") \
    X(S_WC_BACK, "Foi e voltou", "There and back") \
    X(S_WC_EMPTY, "O depósito acabou antes", "The deposit ran out first") \
    X(S_WC_IDLE, "Não pediu nada", "Asked for nothing") \
    X(S_WC_FAULT, "O programa falhou", "The program failed") \
    X(S_WC_NO_WORKS, "Ação indisponível aqui", "Action unavailable here") \
    X(S_WC_MAX_LEVEL, "Nível máximo", "Already at top level") \
    X(S_WC_NO_ROOM, "Sem célula livre", "No free cell") \
    X(S_WC_KNOWN, "Pesquisa já concluída", "Already researched") \
    X(S_WC_BAD_KIND, "Tipo inválido", "Invalid kind") \
    X(S_WC_NO_PATTERN, "Formação ausente", "Missing formation") \
    X(S_WC_NO_CHARGE, "Carga mágica insuficiente", "Not enough charge") \
    X(S_WC_BUSY, "Ainda em uso ou em pausa", "Busy or on cooldown") \
    X(S_WC_LATE, "Vocação indisponível", "Vocation unavailable") \
    X(S_WC_ONLY_ONE, "Já há um monumento", "Monument already exists") \
    X(S_WC_LOCKED, "Módulo bloqueado", "Module locked") \
    X(S_WC_NEEDS_BARRACKS, "Falta um quartel", "Missing barracks") \
    X(S_WC_NEEDS_LAB, "Falta um laboratório", "Missing lab") \
    X(S_WC_NEEDS_WORKSHOP, "Falta uma oficina", "Missing workshop") \
    X(S_WC_NO_SCHOOL, "Sem local de treinamento", "No training site") \
    X(S_WC_STEPS, "Limite de passos atingido", "Step limit reached") \
    X(S_WQ_PATTERN, "Que formação o feitiço exige? Em que posições estavam os ratos nesse turno?", "What formation does this spell require? Where were the rats on that turn?") \
    X(S_WQ_CHARGE, "Quanto custava o feitiço e quanta carga a colônia tinha nesse turno?", "What was the spell price and how much charge did the colony have that turn?") \
    X(S_AR_NO_REQUEST, "O programa terminou sem pedir uma ação.", "The program finished without requesting an action.") \
    X(S_AR_REST_REQUEST, "O programa pediu descanso.", "The program requested rest.") \
    X(S_WC_OTHER, "Pedido impossível", "Impossible request") \
    X(S_WQ_CELL, "O que havia naquela célula antes do pedido? Veja de onde vem a direção, e quem confere se dá para pisar lá.", \
      "What was on that cell before the request? See where the direction comes from, and who checks that the rat can step there.") \
    X(S_WQ_TARGET, "O alvo ainda estava ao lado? Ele pode ter mudado depois de escolhido: quando o código volta a olhar?", \
      "Was the target still beside it? It may have changed after being chosen: when does the code look again?") \
    X(S_WQ_LOAD, "O que o rato levava naquela hora? O pedido depende da carga, e talvez o código não pergunte por ela.", \
      "What was the rat carrying then? The request depends on the load, and the code may not be asking about it.") \
    X(S_WQ_TIRED, "Quanto fôlego sobrava alguns turnos antes? Onde parar rende mais descanso: no caminho ou em outro lugar?", \
      "How much breath was left some turns before? Where does stopping give more rest: on the way, or elsewhere?") \
    X(S_WQ_MEANS, "O que faltava, e dava para saber antes de pedir? Um pedido recusado todo turno costuma ser uma condição que falta.", \
      "What was missing, and could it be known before asking? A request refused every turn is often a missing condition.") \
    X(S_WQ_TRADE, "Quem recebeu essa tarefa? Nem toda classe faz tudo: em que ponto o código separa os ofícios?", \
      "Who was given this job? Not every class does everything: where does the code tell the trades apart?") \
    X(S_WQ_STUNNED, "Este turno foi perdido por um anterior: o programa falhou, pensou demais ou pisou em cola. Olhe os turnos de antes.", \
      "This turn was lost because of an earlier one: the program failed, thought too much or stepped on glue. Look at those.") \
    X(S_WQ_SPELL, "Um feitiço da própria colônia proíbe isso enquanto dura. O código sabe qual está valendo?", \
      "A spell of the colony itself forbids this while it lasts. Does the code know which one is on?") \
    X(S_WQ_RESTING, "Por que havia um rato parado bem ali? Descansar faz falta, mas o lugar também se escolhe.", \
      "Why was a rat standing right there? Rest is needed, but the place can be chosen too.") \
    X(S_WQ_WORKING, "O da frente trabalhava. Quantos cabem em volta do mesmo alvo, e o que faz quem chega depois?", \
      "The one ahead was working. How many fit around the same target, and what does the next one to arrive do?") \
    X(S_WQ_QUEUE, "Uma fila anda no passo do primeiro. Por que tantos ratos escolheram o mesmo caminho ao mesmo tempo?", \
      "A queue moves at the pace of the first. Why did so many rats choose the same way at the same time?") \
    X(S_WQ_RACE, "Dois quiseram a mesma célula, e só cabe um: este ficou de fora. Como ele poderia saber o que o outro escolheu?", \
      "Two wanted the same cell, and only one fits: this one stayed out. How could it know what the other chose?") \
    X(S_WQ_FOE, "Havia um inimigo ali. Era caso de contornar, de lutar ou de esperar? O código distingue os três?", \
      "There was an enemy there. Was it time to go around, to fight or to wait? Does the code tell the three apart?") \
    X(S_WQ_BACK, "O rato voltou para onde estava, com a mesma carga. O destino mudou, ou ele não lembrava de onde vinha?", \
      "The rat went back to where it was, with the same load. Did the goal change, or did it not remember where it came from?") \
    X(S_WQ_EMPTY, "Outro levou o último pedaço no mesmo turno. Quantos foram mandados para o que só dava para um?", \
      "Another took the last piece in the same turn. How many were sent to what was enough for one?") \
    X(S_WQ_IDLE, "Que caminho pelo código chega ao fim sem pedir nada? Se a ideia era descansar, stay() diz isso.", \
      "Which path through the code ends without asking for anything? If the idea was to rest, stay() says so.") \
    X(S_WQ_FAULT, "O programa parou nesta linha. Que valor ela recebeu que você não esperava?", \
      "The program stopped at this line. Which value did it get that you did not expect?") \
    X(S_WV_TITLE, "AÇÕES PERDIDAS · %s", "LOST ACTIONS · %s") \
    X(S_WV_MATCH, "a partida toda", "the whole match") \
    X(S_WV_ROUND, "esta rodada", "this round") \
    X(S_WV_RECENT, "últimos 10 turnos", "last 10 turns") \
    X(S_WV_SUM, "%d de %d turnos de rato: %d%%. À toa: %d*", "%d of %d rat turns: %d%%. To no use: %d*") \
    X(S_WV_SPARE, "* a regra aceitou, mas não rendeu nada: conta à parte", "* allowed, but nothing came of it: counted apart") \
    X(S_WV_NOTHING_YET, "Jogue alguns turnos: cada ação perdida aparece aqui, com o motivo e a linha do código que a pediu.", \
      "Play some turns: every lost action shows up here, with the reason and the line of code that asked for it.") \
    X(S_WV_NOTHING, "Nenhuma ação perdida nestes turnos.", "No action lost in these turns.") \
    X(S_WV_WHY, "POR QUÊ", "WHY") \
    X(S_WV_HOW_OFTEN, "%d vez(es), com %d rato(s). A última: turno %d, rato %d.", "%d time(s), with %d rat(s). The last: turn %d, rat %d.") \
    X(S_WV_ORDERS, "%d pedido(s) da colônia. O último: turno %d.", "%d request(s) of the colony. The last: turn %d.") \
    X(S_WV_WORDS, "Palavras: %s", "Words: %s") \
    X(S_WV_NO_LINE, "(nenhuma linha agiu)", "(no line acted)") \
    X(S_WV_OUTSIDE, "(fora do seu código)", "(not in your code)") \
    X(S_WV_CURVE, "PERDAS AO LONGO DA PARTIDA", "LOSSES ALONG THE MATCH") \
    X(S_WV_CURVE_LEGEND, "^ o código mudou", "^ the code changed") \
    X(S_WV_VERSIONS, "A CADA VERSÃO DO CÓDIGO", "WITH EACH VERSION OF THE CODE") \
    X(S_WV_VERSIONS_HEAD, "vers   turnos  perdeu      %        *", "code   turns     lost      %        *") \
    X(S_WV_NOT_YOURS, "Nenhuma linha do seu código pediu isso.", "No line of your code asked for that.") \
    X(S_WV_NO_FILE, "%s não está mais no projeto.", "%s is not in the project any more.") \
    X(S_WV_AT_LINE, "%s. Foi esta linha que pediu.", "%s. This is the line that asked.") \
    X(S_WV_REWRITTEN, "%s. A linha já foi reescrita: era por aqui.", "%s. That line has been rewritten: it was around here.") \
    X(S_WV_WORST, "%d%% das ações perdidas. %s (%d), %s. F3 e A.", "%d%% of the actions lost. %s (%d), %s. F3 and A.") \
    X(S_WV_LAST_ROUND, "Rodada passada: %s", "Last round: %s") \
    X(S_WV_CARD_FIRST, "Primeiro a mesa: ESC volta a ela. Depois de jogar ou escrever, Enter e R funcionam aqui.", \
      "The table first: ESC goes back to it. Once you are writing or playing, Enter and R work here.") \
    X(S_WV_HELP, "↑↓ motivo  ←→ período  Enter linha no código  R turno no replay  1-8 aba  ESC sair", \
      "↑↓ reason  ←→ period  Enter line in the code  R turn in the replay  1-8 tab  ESC leave") \
    X(S_MO_TROOPS, "Tropas", "Troops") \
    X(S_MO_STORES, "Inventário", "Inventory") \
    X(S_MO_ECONOMY, "Economia", "Economy") \
    X(S_MO_TACTICS, "Tático", "Tactics") \
    X(S_MO_PROFILER, "Profiler", "Profiler") \
    X(S_MO_EVENTS, "Eventos", "Events") \
    X(S_MO_LOSSES, "Perdas", "Losses") \
    X(S_MO_ANALYTICS, "Analytics", "Analytics") \
    X(S_STUDIO_COMPACT, "F5 rodar  F6 trilha  F7 memória  F8 seguir  F10 foco  Ctrl+E ajuda", \
      "F5 run  F6 trail  F7 memory  F8 next  F10 focus  Ctrl+E help") \
    X(S_FOCUS_COMPACT, "F10 voltar  F5 rodar  Ctrl+B parada  Ctrl+Z desfazer  F9 manual", \
      "F10 back  F5 run  Ctrl+B break  Ctrl+Z undo  F9 manual") \
    X(S_MO_HELP_TROOPS, "1-8/Tab aba  ↑↓ rato  V vistas  L acessos  PgUp/PgDn passo  C código  Enter mapa  ESC sair", \
      "1-8/Tab tab  ↑↓ rat  V views  L accesses  PgUp/PgDn step  C code  Enter map  ESC leave") \
    X(S_MO_HISTORY, "Acessos à memória · r%d e mural da colônia", "Memory accesses · r%d and colony board") \
    X(S_MO_HISTORY_KEYS, "←→ acesso   PgUp/PgDn página   C código   V voltar", "←→ access   PgUp/PgDn page   C code   V back") \
    X(S_MO_TRUNCATED, "Histórico truncado aos últimos %d acessos.", "History truncated to the last %d accesses.") \
    X(S_MO_NO_ACCESS, "Sem acessos registrados nesta vista.", "No recorded accesses in this view.") \
    X(S_MO_COLONY, "colônia", "colony") \
    X(S_MO_OLD_CODE, "O código mudou desde este acesso.", "The code changed since this access.") \
    X(S_MO_ACCESS_HEAD, "Turno  Quem     Chamada          Antes → Depois", "Turn   Who      Call             Before → After") \
    X(S_MO_WINDOW, "Turnos observados: %d · r%d", "Observed turns: %d · r%d") \
    X(S_MO_ROUTE, "Posição (%d,%d) → (%d,%d)   Carga %d", "Position (%d,%d) → (%d,%d)   Cargo %d") \
    X(S_MO_DEST, "Destino pedido (%d,%d)", "Requested destination (%d,%d)") \
    X(S_MO_CONSECUTIVE, "Turnos seguidos até agora", "Consecutive turns through now") \
    X(S_MO_STILL, "Sem mudar de posição  %2d    Sem pedido  %2d", "No position change   %2d    No request  %2d") \
    X(S_MO_BLOCKED, "Pedidos recusados ou bloqueados  %2d", "Refused or blocked requests  %2d") \
    X(S_MO_CARGO, "Turnos com a mesma quantidade de carga  %d", "Turns ending with the same amount of cargo  %d") \
    X(S_MO_PERIOD, "As posições se repetem a cada %d turnos.", "Positions repeat every %d turns.") \
    X(S_MO_BUDGET, "Nesta janela   stay()  %d    Limite de passos  %d", "In this window   stay()  %d    Step limit  %d") \
    X(S_MO_LIVE, "Jogue um turno com o seu programa para ver os dados.", "Play one live turn with your program to see the data.") \
    X(S_MO_TURN_END, "Turno    Posição final    Carga    Observação", "Turn     End position     Cargo    Observation") \
    X(S_MO_VECTOR, "Vetor local", \
      "Local array") \
    X(S_MO_STACK, "Pilha no mural", \
      "Shared stack") \
    X(S_MO_QUEUE, "Fila no mural", \
      "Shared queue") \
    X(S_MO_VECTOR_RULE, "Cada linha mostra uma posição de recall do rato.", \
      "Each row shows one recall slot of this rat.") \
    X(S_MO_STACK_RULE, "Leitura opcional: [0] = tamanho, dados em [1..255].", \
      "Optional layout: [0] = size, data in [1..255].") \
    X(S_MO_QUEUE_RULE, "Leitura opcional: [0] = início, [1] = fim exclusivo. Índices relativos aos dados em [2..255].", \
      "Optional layout: [0] = head, [1] = exclusive end. Indices relative to data in [2..255].") \
    X(S_MO_INVALID, "Índices incompatíveis com esta vista.", \
      "Indices do not match this layout.") \
    X(S_MO_EMPTY_STRUCT, "Estrutura vazia", \
      "Empty structure") \
    X(S_MO_TOP, "topo", \
      "top") \
    X(S_MO_HEAD, "frente", \
      "front") \
    X(S_MO_STRUCT_KEYS, "V outra vista  L acessos  ←→ página  ↑↓ rato  1 detalhes", \
      "V next view  L accesses  ←→ page  ↑↓ rat  1 details") \
    X(S_MO_HELP_LOOK, "1-8 ou Tab muda de aba  F7 turno  F1 arena  F2 código  ESC sair", \
      "1-8 or Tab changes tab  F7 turn  F1 arena  F2 code  ESC leave") \
    X(S_MO_HELP_TACTICS, "1-8 ou Tab aba  ↑↓ rato no centro  V visão do mapa  F7 turno  ESC sair", \
      "1-8 or Tab tab  ↑↓ rat in the middle  V view of the map  F7 turn  ESC leave") \
    X(S_MO_HELP_PROFILER, "1-8 ou Tab aba  ↑↓ função  F filtro  Enter linha mais cara no código  F7 turno  ESC sair", \
      "1-8 or Tab tab  ↑↓ function  F filter  Enter costliest line in the code  F7 turn  ESC leave") \
    X(S_MO_HELP_EVENTS, "1-8 ou Tab aba  ←→ assunto  ↑↓ evento  Enter vê o turno no replay  ESC sair", \
      "1-8 or Tab tab  ←→ subject  ↑↓ event  Enter see the turn in the replay  ESC leave") \
    X(S_MO_HELP_RANKING, "1-8 ou Tab aba  ←→ ordem  ↑↓ rato  Enter abre o rato em Tropas  ESC sair", \
      "1-8 or Tab tab  ←→ order  ↑↓ rat  Enter opens the rat in Troops  ESC leave") \
    X(S_MO_RATS_HEAD, "id   ofício     vida  carga  ativo", "id   trade      hp    cargo  busy") \
    X(S_MO_RAT_TURNS, "Em %d turno(s): andou %d, carga %d, obras %d, luta %d", \
      "In %d turn(s): walked %d, cargo %d, works %d, fight %d") \
    X(S_MO_RAT_IDLE, "Descansou %d, não rendeu %d: ativo em %d%% deles", "Rested %d, got nothing done %d: busy in %d%% of them") \
    X(S_MO_NO_REPORTS, "O save desta partida não trouxe o código da época: não há o que mostrar. Jogue um turno (F7) para ver.", \
      "The save of this match came without the code of the time: there is nothing to show. Play a turn (F7) to see it.") \
    X(S_MO_RAT_GONE, "Esse rato não está na arena agora.", "That rat is not on the arena now.") \
    X(S_MO_WIN_HOME, "MATERIAIS", "MATERIALS") \
    X(S_MO_HOME_HEAD, "            no ninho              com ratos", "            in the nest            on rats") \
    X(S_MO_WIN_ITEMS, "ITENS", "ITEMS") \
    X(S_MO_ITEMS_HEAD, "item            comum  finos  em uso", "item            plain   fine  in use") \
    X(S_MO_ITEMS_HOW, "craft() faz, equip() veste, hand() entrega. Sobre um achado, on_item dá a nota.", \
      "craft() makes, equip() puts on, hand() gives. On top of a find, on_item gives the note.") \
    X(S_MO_NO_WORKSHOP, "Sem oficina de pé: nada se fabrica.", "No workshop standing: nothing is made.") \
    X(S_MO_CRAFTED, "Feitos: %d, finos %d. Tipos finos: %d de %d.", "Made: %d, fine %d. Kinds made fine: %d of %d.") \
    X(S_MO_WIN_AWAY, "COM OS RATOS", "ON THE RATS") \
    X(S_MO_WIN_FINDS, "NO CHÃO", "ON THE GROUND") \
    X(S_MO_NO_FINDS, "Nenhum objeto à vista. Eles ficam em cantos, longe dos ninhos, e caem de quem morre.", \
      "No object in sight. They lie in corners, far from the nests, and fall from whoever dies.") \
    X(S_MO_FIND, "(%d,%d)", "(%d,%d)") \
    X(S_MO_FIND_FAR, "a %d do ninho", "%d from the nest") \
    X(S_MO_FINDS_MORE, "e mais %d", "and %d more") \
    X(S_MO_AWAY_HEAD, "rato carga           veste        ofício", "rat  cargo           wears        trade") \
    X(S_MO_WIN_CURVES, "AO LONGO DA PARTIDA", "ALONG THE MATCH") \
    X(S_MO_CURVE_STORED, "Bytes no ninho", "Bytes in the nest") \
    X(S_MO_CURVE_IN, "Entrou (tudo)", "Came in (all)") \
    X(S_MO_CURVE_OUT, "Saiu (tudo)", "Went out (all)") \
    X(S_MO_CURVE_RATS, "Ratos vivos", "Rats alive") \
    X(S_MO_CURVE_MOST, "máximo %d", "at most %d") \
    X(S_MO_WIN_ROUNDS, "POR RODADA · os quatro materiais somados", "BY ROUND · the four materials together") \
    X(S_MO_ROUNDS_HEAD, "rod  turnos  trouxe produção outros gastou ratos obras", "rnd  turns   hauled     made  other  spent  rats works") \
    X(S_MO_WIN_REACH, "O QUE DÁ PARA PAGAR", "WHAT IT CAN PAY FOR") \
    X(S_MO_UPKEEP, "Manutenção: %d bytes a cada %d turnos; a próxima em %d.", "Upkeep: %d bytes every %d turns; the next in %d.") \
    X(S_MO_WORTH, "Pontos: %d, dos quais %d são bytes parados. Dívida: %d%%.", "Points: %d, of which %d are idle bytes. Debt: %d%%.") \
    X(S_MO_WIN_STAND, "COLÔNIA", "COLONY") \
    X(S_MO_NEST, "Ninho: %d de %d de vida", "Nest: %d of %d hp") \
    X(S_MO_FOE_NEST, "Ninho rival: %d de %d, em (%d,%d)", "Rival nest: %d of %d, at (%d,%d)") \
    X(S_MO_FOE_NEST_HIDDEN, "Ninho rival: fora de vista", "Rival nest: out of sight") \
    X(S_MO_FOUGHT, "Baixas: %d · abatidos: %d", "Lost: %d · beaten: %d") \
    X(S_MO_TROOP_KINDS, "Tropa:", "Troop:") \
    X(S_MO_WIN_ENEMIES, "INIMIGOS À VISTA", "ENEMIES IN SIGHT") \
    X(S_MO_ENEMIES_HEAD, "quem          id  lugar     vida   do ninho", "who           id  place     hp     from nest") \
    X(S_MO_NO_ENEMY, "Ninguém à vista. O que a colônia não enxerga não aparece aqui.", \
      "Nobody in sight. What the colony cannot see is not shown here.") \
    X(S_MO_BUG, "inseto", "bug") \
    X(S_MO_WIN_WORKS, "OBRAS", "WORKS") \
    X(S_MO_WORKS_HEAD, "obra       nível  lugar     vida   do ninho", "work       level  place     hp     from nest") \
    X(S_MO_NO_WORKS, "Nada construído ainda.", "Nothing built yet.") \
    X(S_MO_WORK_LEFT, "%4d  (%2d,%2d)  falta trabalho: %d", "%4d  (%2d,%2d)  work left: %d") \
    X(S_MO_WIN_THINKERS, "QUEM MAIS PENSOU", "WHO THOUGHT THE MOST") \
    X(S_MO_THINKERS_HEAD, "passos no turno, de %d", "steps in the turn, of %d") \
    X(S_MO_HEAT, "calor %d%%", "heat %d%%") \
    X(S_MO_WIN_STEPS, "PASSOS POR RATO", "STEPS PER RAT") \
    X(S_MO_STEPS_MOST, "máximo %d, agora %d   ^ o código mudou", "at most %d, now %d   ^ the code changed") \
    X(S_MO_WIN_EVENTS, "EVENTOS · %d", "EVENTS · %d") \
    X(S_MO_EV_ALL, "tudo", "all") \
    X(S_MO_EV_TROUBLE, "problemas", "trouble") \
    X(S_MO_EV_FIGHT, "combate", "combat") \
    X(S_MO_EV_HAUL, "coleta", "hauling") \
    X(S_MO_EV_WORK, "obras", "works") \
    X(S_MO_EV_ROUND, "rodada", "round") \
    X(S_MO_EV_NONE, "Nada sobre isso por enquanto.", "Nothing about this so far.") \
    X(S_MO_WIN_RANKING, "RATOS · %s", "RATS · %s") \
    X(S_MO_BY_BUSY, "do mais ocupado ao mais parado", "from the busiest to the idlest") \
    X(S_MO_BY_LOAD, "por entrega em 100 turnos", "by delivery in 100 turns") \
    X(S_MO_BY_LOST, "por ações perdidas em 100 turnos", "by actions lost in 100 turns") \
    X(S_MO_BY_AGE, "por turnos de vida", "by turns alive") \
    X(S_MO_RANKING_HEAD, "    rato    ofício     turnos ocupado  andou  carga  obras   luta entrega em 100  perdeu  dano", \
      "    rat     trade       turns    busy walked  cargo  works  fight deliver in 100    lost  hurt") \
    X(S_MO_RANKING_NONE, "Jogue alguns turnos para comparar os ratos.", "Play some turns to compare the rats.") \
    X(S_MO_RANKING_HOW, "ocupado: andou, carregou, trabalhou ou lutou, e deu certo. Menos de 10 turnos: fim da lista.", \
      "busy: walked, hauled, worked or fought, and it worked out. Fewer than 10 turns: end of the list.") \
    X(S_AR_WIN_COSTS, "CUSTO POR FUNÇÃO", "COST BY FUNCTION") \
    X(S_AR_COST_TOTAL, "%d passos da colônia no turno %d.", "%d steps of the colony in turn %d.") \
    X(S_AR_COST_HEAD, "função             passos   %  chama aloca   linha mais cara", "function           steps    %  calls allocs   costliest line") \
    X(S_AR_PAUSED_BY, "Pausado no turno %d: %s.", "Paused at turn %d: %s.") \
    X(S_AR_RESTARTED, "Partida reiniciada com a seed %u.", "Match restarted with seed %u.") \
    X(S_AR_NEW_BUILD, "Build %d vale a partir do turno %d. Shift+R repete com este código.", \
                      "Build %d applies from turn %d. Shift+R retries with this code.") \
    X(S_AR_SAVED, "Projeto salvo.", "Project saved.") \
    X(S_AR_SAVE_FAIL, "Não consegui salvar o projeto.", "Could not save the project.") \
    X(S_AR_RECOVERED, "O arquivo do projeto estava danificado; abri a cópia de segurança.", \
                      "The project file was damaged; the backup copy was opened.") \
    X(S_UNSAVED, " NÃO SALVO ", " NOT SAVED ") \
    X(S_AR_BUILD_OLD, "código mudou: F5 compila", "code changed: F5 builds") \
    X(S_AR_LEAVE_UNSAVED, "Este campo não foi salvo: o que você mudou se perde. Peça de novo para sair assim mesmo.", \
                          "This field was not saved: what you changed would be lost. Ask again to leave anyway.") \
    X(S_STUDIO_TOO_BIG, "O arquivo passou de 16 KiB: nada foi executado nem salvo. Corte uma parte.", \
                        "The file went over 16 KiB: nothing was run or saved. Cut a part of it.") \
    X(S_STUDIO_LEAVE_UNSAVED, "Não consegui salvar esta missão. Peça de novo para trocar assim mesmo.", \
                              "Could not save this mission. Ask again to switch anyway.") \
    X(S_STUDIO_OLD_REPORT, "(do código de antes da última mudança)", "(from the code before your last change)") \
    X(S_AR_LOST, "O projeto e a cópia estavam danificados. Guardei o que restou num arquivo .bad e abri o código inicial.", \
                 "The project and its copy were damaged. What was left is in a .bad file, and the first code was opened.") \
    X(S_AR_R07_INTRO, "R-07: Estes ratos obedecem a código, não a gritos. E ensaia; F2 abre o programa.", \
                      "R-07: These rats obey code, not shouting. E rehearses; F2 opens the program.") \
    X(S_AR_R07_WON, "R-07: A despensa está cheia. Nunca vi esses ratos tão organizados.", \
                    "R-07: The pantry is full. I have never seen these rats so organised.") \
    X(S_AR_R07_LOST, "R-07: Não deu desta vez. O F3 mostra o que cada rato decidiu e por quê.", \
                     "R-07: Not this time. F3 shows what each rat decided and why.") \
    X(S_AR_WIN_TREE, "ARENA/", "ARENA/") \
    X(S_AR_WIN_BUILD, "COMPILAÇÃO", "BUILD") \
    X(S_AR_NO_FILE, "Nenhum arquivo aberto. Ctrl+T vai à árvore; Enter abre.", "No file open. Ctrl+T goes to the tree; Enter opens.") \
    X(S_AR_PROMPT_NEW_FILE, "novo arquivo: ", "new file: ") \
    X(S_AR_PROMPT_NEW_DIR, "nova pasta: ", "new folder: ") \
    X(S_AR_PROMPT_MOVE, "mover ou renomear para: ", "move or rename to: ") \
    X(S_AR_PROMPT_FIND, "buscar: ", "find: ") \
    X(S_AR_CONFIRM_DELETE, "apagar %s? (s/n)", "delete %s? (y/n)") \
    X(S_AR_TABS_FULL, "Seis abas abertas: feche uma com Ctrl+W.", "Six tabs open: close one with Ctrl+W.") \
    X(S_AR_NOT_FOUND, "Não encontrado: %s", "Not found: %s") \
    X(S_AR_NO_ERROR, "A última build não tem erro para mostrar.", "The last build has no error to show.") \
    X(S_WT_BAD_PATH, "caminho inválido: use letras, números, . _ - e no máximo 4 pastas, dentro do projeto", \
                     "invalid path: use letters, digits, . _ - and at most 4 folders, inside the project") \
    X(S_WT_EXISTS, "já existe", "already exists") \
    X(S_WT_NOT_FOUND, "não existe", "does not exist") \
    X(S_WT_NO_PARENT, "a pasta de destino não existe (crie com mkdir)", "the target folder does not exist (create it with mkdir)") \
    X(S_WT_NOT_DIR, "não é uma pasta", "is not a folder") \
    X(S_WT_IS_DIR, "é uma pasta", "is a folder") \
    X(S_WT_NOT_EMPTY, "a pasta não está vazia (use rm -r)", "the folder is not empty (use rm -r)") \
    X(S_WT_FULL, "o projeto está cheio (64 itens ou 128 KiB)", "the project is full (64 items or 128 KiB)") \
    X(S_WT_TOO_BIG, "arquivo grande demais (16 KiB)", "file too big (16 KiB)") \
    X(S_WT_INTO_ITSELF, "uma pasta não cabe dentro dela mesma", "a folder cannot go inside itself") \
    X(S_AR_WIN_UNITS, "RATOS", "RATS") \
    X(S_AR_WIN_DETAIL, "RATO %d · ÚLTIMO TURNO", "RAT %d · LAST TURN") \
    X(S_AR_WIN_MATCH, "PARTIDA · ANTES E DEPOIS", "MATCH · BEFORE AND AFTER") \
    X(S_AR_WIN_HISTORY, "TURNOS", "TURNS") \
    X(S_AR_D_CALLED, "Chamadas: %s", "Calls: %s") \
    X(S_AR_D_STEPS, "Passos: %d de %d", "Steps: %d of %d") \
    X(S_AR_D_IGNORED, "Ações ignoradas: %d (a primeira na linha %d): um rato faz uma ação por turno", \
                      "Ignored actions: %d (the first at line %d): a rat does one action per turn") \
    X(S_AR_D_INTENT, "Intenção: %s (%s)", "Intent: %s (%s)") \
    X(S_AR_D_SEEN, "Nessa hora: %s", "At that moment: %s") \
    X(S_AR_D_STEP, "Passo a passo: %d de %d  (PgUp e PgDn andam)", "Step by step: %d of %d  (PgUp and PgDn walk)") \
    X(S_AR_D_STEP_MORE, "Passo a passo: %d de %d  (PgUp e PgDn; o turno teve %d)", "Step by step: %d of %d  (PgUp and PgDn; the turn had %d)") \
    X(S_AR_D_NO_STEP, "Passo a passo: jogue um turno (F7) e ande por ele com PgUp e PgDn.", \
                      "Step by step: play a turn (F7) and walk through it with PgUp and PgDn.") \
    X(S_AR_D_WATCH, "Vigia: %s = %s  (W troca, N vai à próxima mudança)", "Watch: %s = %s  (W cycles, N goes to the next change)") \
    X(S_AR_D_WATCH_HINT, "W marca uma variável do passo para vigiar.", "W marks a variable of the step to watch.") \
    X(S_AR_D_NO_INTENT, "Intenção: nenhuma: o rato ficou parado", "Intent: none: the rat stood still") \
    X(S_AR_D_OUTPUT, "printf:", "printf:") \
    X(S_AR_D_MEMORY, "Memória (recall 0-7):", "Memory (recall 0-7):") \
    X(S_AR_D_BOARD, "Mural (compartilhado): %d em uso", "Board (shared): %d in use") \
    X(S_AR_D_BOARD_MORE, "+%d", "+%d") \
    X(S_AR_D_TOTALS, "Pegou %d · entregou %d · recusas %d · bloqueios %d · dano %d", \
                     "Took %d · delivered %d · refused %d · blocked %d · damage %d") \
    X(S_AR_D_TABLE, "            build  turno  bytes   passos  recusas", \
                    "            build   turn  bytes    steps  refused") \
    X(S_AR_D_THIS, "esta", "this") \
    X(S_AR_D_BEFORE, "anterior", "previous") \
    X(S_AR_D_NO_BEFORE, "Sem partida anterior. Mude o código, F5 e Shift+R para comparar.", \
                        "No previous match. Change the code, F5 and Shift+R to compare.") \
    X(S_AR_D_HIST_HEAD, "turno bytes eventos passos sinais", "turn  bytes events  steps  signals") \
    X(S_AR_D_LEGEND, "m mordida i inseto r recusa X erro d esgotou b entrega F fim", \
                     "m bite i bug r refused X error d dry b delivery F end") \
    X(S_AR_WIN_DOCS, "DOCUMENTAÇÃO", "DOCUMENTATION") \
    X(S_AR_ERR, "erro", "error") \
    X(S_AR_ERR_AT, "erro l.%d", "error l.%d") \
    X(S_OPT_MUSIC_MODE, "Modo da rádio (RAT-FM)", "Radio mode (RAT-FM)") \
    X(S_OPT_MUSIC_INTENSITY, "Intensidade musical", "Music intensity") \
    X(S_OPT_INT_LOW, "suave", "soft") \
    X(S_OPT_INT_NORM, "normal", "normal") \
    X(S_OPT_INT_HIGH, "intensa", "vivid") \
    X(S_HELP_STORY, "  historia modo história: batalhas progressivas até BFS", \
                    "  story    story mode: progressive battles up to BFS") \
    X(S_HELP_PRATICA, "  pratica  arena livre para treinar e testar bots", \
                      "  practice free arena sandbox to train and test bots") \
    X(S_HELP_RADIO, "  radio    controla a RAT-FM (next, prev, mode)", \
                    "  radio    controls RAT-FM (next, prev, mode)") \
    X(S_RADIO_USAGE, "Use: radio | radio next | radio prev | radio list | radio play <0-13> | radio mode adaptive|focus|ambient|jungle", \
                     "Use: radio | radio next | radio prev | radio list | radio play <0-13> | radio mode adaptive|focus|ambient|jungle") \
    X(S_RADIO_NOW, "RAT-FM: %s · modo: %s · fase: %s (Alt+N prox, Alt+P ant, Alt+M modo)", \
                   "RAT-FM: %s · mode: %s · phase: %s (Alt+N next, Alt+P prev, Alt+M mode)") \
    X(S_RADIO_MODE_SET, "RAT-FM modo: %s", "RAT-FM mode: %s") \
    X(S_ST_TITLE, "MODO HISTÓRIA · CRÔNICAS DO SETOR 7", "STORY MODE · SECTOR 7 CHRONICLES") \
    X(S_ST_BRIEFING, "TRANSMISSÃO", "TRANSMISSION") \
    X(S_ST_OBJECTIVE, "OBJETIVO", "OBJECTIVE") \
    X(S_ST_COMMANDS, "COMANDOS DO CAPÍTULO", "CHAPTER COMMANDS") \
    X(S_ST_HINT, "DICA TÁTICA", "TACTICAL TIP") \
    X(S_ST_LOCKED, "Capítulo bloqueado. Vença o capítulo anterior para liberar (ou pressione U para liberar tudo).", \
                   "Chapter locked. Win the previous chapter to unlock (or press U to unlock all).") \
    X(S_ST_UNLOCKED_ALL, "Todos os capítulos da história foram liberados para treino.", \
                         "All story chapters unlocked for training.") \
    X(S_ST_PROGRESS, "%d de %d capítulos concluídos", "%d of %d chapters cleared") \
    X(S_ST_RECORD, "Concluído %dx · melhor: %d turnos", "Cleared %dx · best: %d turns") \
    X(S_ST_RECORD_BATTLE, "Concluído %dx · melhor saldo: %+d pts", "Cleared %dx · best lead: %+d pts") \
    X(S_ST_HELP, "↑↓ escolher  Enter jogar  C cutscene  G guia  U liberar  Esc voltar", \
                 "↑↓ choose  Enter play  C cutscene  G guide  U unlock  Esc back") \
    X(S_ST_WON_NEXT, "Capítulo concluído! F8 avança para: %s (Esc volta ao Modo História).", \
                     "Chapter cleared! F8 advances to: %s (Esc returns to Story Mode).") \
    X(S_ST_WON_ALL, "Campanha concluída! O Setor 7 está salvo. Esc volta ao Modo História.", \
                    "Campaign complete! Sector 7 is saved. Esc returns to Story Mode.") \
    X(S_PR_TITLE, "ARENA · PRÁTICA INDEPENDENTE", "ARENA · INDEPENDENT PRACTICE") \
    X(S_PR_INTRO, "Pratique livremente para batalhas sem depender do progresso do RatStudio.", \
                  "Practice freely for battles independently of RatStudio progression.") \
    X(S_PR_FREE_BATTLE, "Batalha Livre (API completa · configurar rival e mapa)", \
                        "Free Battle Sandbox (full API · configure rival and map)") \
    X(S_PR_STORY_MODE, "Modo História (Crônicas do Setor 7 · 10 capítulos)", \
                       "Story Mode (Sector 7 Chronicles · 10 chapters)") \
    X(S_PR_HELP, "↑↓ escolher  Enter abrir  Esc fechar", "↑↓ choose  Enter open  Esc close") \
    X(S_HELP_GUIAS, "  guias    Academia do R-07: tutoriais, perfil e dicas", \
                    "  guides   R-07's Academy: tutorials, profile & tips") \
    X(S_TERM_WELCOME3, "Novo aqui? Digite 'guias' (ou 'historia', 'pratica', 'estudio').", \
                       "New here? Type 'guides' (or 'story', 'practice', 'studio').") \
    X(S_GD_TITLE, "ACADEMIA DO R-07 · TUTORIAIS E GUIAS INTERATIVOS", \
                  "R-07'S ACADEMY · INTERACTIVE TUTORIALS & GUIDES") \
    X(S_GD_CHECKIN_TITLE, "PERFIL DO OPERADOR · CHECK-IN COM R-07", \
                          "OPERATOR PROFILE · R-07 CHECK-IN") \
    X(S_GD_CHECKIN_INTRO, "Squeak! Três perguntas rápidas para eu montar sua trilha ideal (nada fica travado!).", \
                          "Squeak! Three quick questions so I can tailor your ideal path (nothing is ever locked!).") \
    X(S_GD_CHECKIN_HELP, "↑↓ ou 1-3 escolhem  Enter confirma  Esc pular para a Academia", \
                         "↑↓ or 1-3 choose  Enter confirms  Esc skip to Academy") \
    X(S_GD_RESULT_TITLE, "SUA TRILHA PERSONALIZADA", "YOUR TAILORED PATH") \
    X(S_GD_PROFILE_FMT, "Perfil: %s · Term: %s · Editor: %s · Código: %s", \
                        "Profile: %s · Term: %s · Editor: %s · Code: %s") \
    X(S_GD_SUGGEST_DIFF, "Dificuldade sugerida para começar: %s", \
                         "Suggested starting difficulty: %s") \
    X(S_GD_RESULT_CTA, "Enter: abrir a Academia com seus módulos recomendados (♦)", \
                       "Enter: open the Academy with your recommended modules (♦)") \
    X(S_GD_HUB_LIST, "MÓDULOS E TUTORIAIS", "MODULES & TUTORIALS") \
    X(S_GD_HUB_PREVIEW, "SOBRE ESTE MÓDULO", "ABOUT THIS MODULE") \
    X(S_GD_RECOMMENDED, "♦ Recomendado para o seu perfil", "♦ Recommended for your profile") \
    X(S_GD_CARDS_COUNT, "%d cartões interativos", "%d interactive cards") \
    X(S_GD_HAS_LIVE, "Inclui tour prático ao vivo com R-07!", "Includes a live hands-on tour with R-07!") \
    X(S_GD_HAS_SANDBOX, "Inclui sandbox prático do editor (sem medo de errar)!", \
                        "Includes a live hands-on editor sandbox (fear-free practice!)") \
    X(S_GD_HAS_WHITEBOARD, "Inclui Lousa Viva animada desenhada pelo R-07!", \
                           "Includes animated R-07 Whiteboard diagrams!") \
    X(S_GD_HUB_HELP, "↑↓ escolher  Enter abrir  S ir ao sugerido  P refazer perfil  F9 manual  Esc voltar", \
                     "↑↓ choose  Enter open  S go to suggested  P retake profile  F9 manual  Esc back") \
    X(S_GD_CARD_PROGRESS, "Cartão %d/%d", "Card %d/%d") \
    X(S_GD_QUIZ_HDR, "MINI-DESAFIO (aperte 1, 2 ou 3):", "MINI-CHALLENGE (press 1, 2 or 3):") \
    X(S_GD_CARD_HELP, "←→ cartão  Espaço/Tab animar lousa  1-3 desafio  Enter prática/próximo  Esc módulos", \
                      "←→ card  Space/Tab step diagram  1-3 quiz  Enter practice/next  Esc modules") \
    X(S_GD_NEXT_CARD, "→ ou Enter: próximo cartão", "→ or Enter: next card") \
    X(S_GD_DONE_MOD, "Enter ou Esc: voltar à lista de módulos", "Enter or Esc: back to module list") \
    X(S_GD_SB_TITLE, "SANDBOX DO EDITOR · EXPERIMENTE SEM MEDO COM R-07", \
                     "EDITOR SANDBOX · EXPERIMENT FEARLESSLY WITH R-07") \
    X(S_GD_SB_EDITOR, "treino.c (pode mexer à vontade!)", "practice.c (edit freely!)") \
    X(S_GD_SB_PANEL, "TREINO COM R-07", "R-07 COACH") \
    X(S_GD_SB_HELP, "Setas/Mouse mover  Ctrl+Z desfazer  Alt+Shift+F organizar  F5 rodar  Ctrl+R reiniciar  Esc sair", \
                    "Arrows/Mouse move  Ctrl+Z undo  Alt+Shift+F format  F5 run  Ctrl+R reset  Esc exit") \
    X(S_CONF_TITLE, "CONFIRMAR SAÍDA", "CONFIRM EXIT") \
    X(S_CONF_TO_TITLE, "Voltar ao menu principal? Seu progresso é salvo automaticamente.", \
                       "Return to the main menu? Your progress is saved automatically.") \
    X(S_CONF_TO_DESK, "Voltar ao terminal do RatOS? Suas alterações serão salvas.", \
                      "Return to the RatOS terminal? Your changes will be saved.") \
    X(S_CONF_TO_STORY, "Voltar ao Modo História (Crônicas do Setor 7)?", \
                       "Return to Story Mode (Sector 7 Chronicles)?") \
    X(S_CONF_TO_CATALOG, "Voltar ao Catálogo Competitivo?", \
                         "Return to the Competitive Catalog?") \
    X(S_CONF_TO_BACK, "Voltar para a tela anterior?", \
                      "Return to the previous screen?") \
    X(S_CONF_YES, "Sim, voltar", "Yes, go back") \
    X(S_CONF_NO, "Continuar aqui", "Stay here") \
    X(S_CONF_HELP, "Enter/S confirmar  Esc/N cancelar  ←→ alternar", \
                   "Enter/Y confirm  Esc/N cancel  ←→ switch") \
    X(S_HELP_CATALOGO, "  catalogo Catálogo competitivo (LeetCode/clássicos · conquistas)", \
                       "  catalog  Competitive catalog (LeetCode classics · achievements)") \
    X(S_CAT_TITLE, "CATÁLOGO · PROGRAMAÇÃO COMPETITIVA (CONQUISTAS)", \
                   "CATALOG · COMPETITIVE PROGRAMMING (ACHIEVEMENTS)") \
    X(S_CAT_STATS, "%d/%d AC · %d/%d Conquistas", "%d/%d AC · %d/%d Achievements") \
    X(S_CAT_LIST, "DESAFIOS CLÁSSICOS (%d)", "CLASSIC CHALLENGES (%d)") \
    X(S_CAT_EMPTY, "Nenhum problema com esse filtro. Aperte R para limpar.", \
                   "No problems match this filter. Press R to reset.") \
    X(S_CAT_ACH_WIN, "CONQUISTAS DO CATÁLOGO", "CATALOG ACHIEVEMENTS") \
    X(S_CAT_ACH_HDR, "Conquistas exclusivas (não travam Estúdio, Arena nem História)", \
                     "Exclusive achievements (never gate Studio, Arena or Story)") \
    X(S_CAT_ACH_NOTE, "Modo competitivo puro: focado em algoritmos e conquistas.", \
                      "Pure competitive mode: focused on algorithms & achievements.") \
    X(S_CAT_EXAMPLE, "EXEMPLO:", "EXAMPLE:") \
    X(S_CAT_HINT_HDR, "DICA ALGORÍTMICA:", "ALGORITHMIC HINT:") \
    X(S_CAT_SOLVED, "● Resolvido! Melhor: %d passos (par: %d)", \
                    "● Solved! Best: %d steps (par: %d)") \
    X(S_CAT_SOLVED_PAR, "♦ Resolvido dentro do par! Melhor: %d passos (par: %d)", \
                        "♦ Solved under par! Best: %d steps (par: %d)") \
    X(S_CAT_OPEN_CTA, "▸ Enter: abrir no RatStudio e programar em C", \
                      "▸ Enter: open in RatStudio and code in C") \
    X(S_CAT_HELP, "↑↓ escolher  Enter abrir  D dificuldade  T tag  A conquistas  H dica  Esc voltar", \
                  "↑↓ choose  Enter open  D difficulty  T tag  A achievements  H hint  Esc back") \
    X(S_CAT_AC_BANNER, "AC! %d/%d casos · %d passos (par %d) · Conquistas: %d/%d", \
                       "AC! %d/%d cases · %d steps (par %d) · Achievements: %d/%d") \
    X(S_CAT_ACH_NEW, "♦ NOVA CONQUISTA DESBLOQUEADA: %s!", \
                     "♦ NEW ACHIEVEMENT UNLOCKED: %s!")

typedef enum {
#define RATOS_STRING_ID(id, pt, en) id,
    RATOS_STRINGS(RATOS_STRING_ID)
#undef RATOS_STRING_ID
    S_COUNT
} StrId;

void i18n_set_lang(Lang lang);
Lang i18n_lang(void);
const char *i18n_lang_code(Lang lang);

/* Shows "^5" where a text says "F5", for keyboards whose F keys do
 * something else. tr() follows it by itself; text that is not in the
 * table goes through i18n_key_names. */
void i18n_show_ctrl_keys(bool show);
void i18n_key_names(const char *text, char *out, size_t size);

/* The string for id in the current language. */
const char *tr(StrId id);

#endif
