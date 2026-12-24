#ifndef RATOS_STRINGS_STUDIO_H
#define RATOS_STRINGS_STUDIO_H

/* The strings of RatStudio: the boot, the missions, the lessons and the terminal. Included by core/i18n.h only. */
#define RATOS_STRINGS_STUDIO(X) \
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
    X(S_MI_NEED_GROWTH, "A saída está certa. Falta o que este exercício treina: um bloco que cresce conforme os dados chegam.", \
                        "The output is right. What this exercise trains is missing: a block that grows as the data arrives.") \
    X(S_MI_NEED_THREAD, "A saída está certa. Falta o que esta missão treina: dar o trabalho a uma thread com thrd_create.", \
                        "The output is right. What this mission trains is missing: give the work to a thread with thrd_create.") \
    X(S_MI_NEED_THREADS, "A saída está certa. Falta o que esta missão treina: dividir o trabalho entre duas threads.", \
                         "The output is right. What this mission trains is missing: split the work between two threads.") \
    X(S_MI_NEED_BITS, "A saída está certa. Falta o que esta missão treina: os operadores de bits &, |, ^, ~, << e >>.", \
                      "The output is right. What this mission trains is missing: the bit operators &, |, ^, ~, << and >>.") \
    X(S_MI_NEED_CALLBACK, "A saída está certa. Falta o que esta missão treina: chamar uma função por um ponteiro guardado.", \
                          "The output is right. What this mission trains is missing: calling a function through a kept pointer.") \
    X(S_MI_NEED_NO_PUN, "A RatVM acertou, mas em C este ponteiro convertido é indefinido e o -O2 pode errar. Copie os bytes com memcpy.", \
                        "The RatVM got it right, but in C this converted pointer is undefined and -O2 may get it wrong. Copy the bytes with memcpy.") \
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
    X(S_CONCEPT_THREADS, "threads", "threads") \
    X(S_CONCEPT_BITS, "bits", "bits") \
    X(S_CONCEPT_CALLBACKS, "callbacks", "callbacks") \
    X(S_CONCEPT_DATA, "dados", "data") \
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
    X(S_FAULT_RACE, "As duas threads podem rodar em qualquer ordem. thrd_join espera uma acabar; um mutex deixa passar uma de cada vez.", \
                    "The two threads may run in any order. thrd_join waits for one to end; a mutex lets one through at a time.") \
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
    X(S_UNIT_RIVAL, "rival %d", "rival %d")

#endif
