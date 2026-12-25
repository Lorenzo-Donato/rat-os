#ifndef RATOS_STRINGS_NOW_H
#define RATOS_STRINGS_NOW_H

/* What to do now, read from the player's text and from the last run. */
#define RATOS_STRINGS_NOW(X) \
    X(S_NW_TITLE, "AGORA", "NOW") \
    X(S_NW_WHERE, "Onde: %s", "Where: %s") \
    X(S_NW_SEEN, "Situação: %s", "Situation: %s") \
    X(S_NW_REASON, "Por quê: %s", "Why: %s") \
    X(S_NW_CHECK, "Pronto quando: %s", "Done when: %s") \
    X(S_NW_LINE, "linha %d: %s", "line %d: %s") \
    X(S_NW_LINE_AT, "%s%slinha %d%s%s", "%s%sline %d%s%s") \
    X(S_NW_FILE_LINE, "%s, linha %d: %s", "%s, line %d: %s") \
    X(S_NW_ALL, "Tudo o que é obrigatório está feito.", "All that is required is done.") \
    X(S_NW_ALL_NEXT, "Tudo o que é obrigatório está feito. Se quiser ir além: %s", "All that is required is done. To go further: %s") \
    X(S_NW_OPEN, "‹ falta fazer", "‹ to do") \
    X(S_NW_WRITTEN, "‹ escrito, falta testar", "‹ written, not tested") \
    X(S_NW_FAILED, "‹ ainda não passa", "‹ does not pass yet") \
    X(S_NW_OPEN_SHORT, "‹ falta", "‹ to do") \
    X(S_NW_WRITTEN_SHORT, "‹ testar", "‹ test it") \
    X(S_NW_FAILED_SHORT, "‹ falha", "‹ fails") \
    X(S_NW_DONE, "‹ feito", "‹ done") \
    \
    X(S_NW_TODO, "Complete o TODO: %s", "Complete the TODO: %s") \
    X(S_NW_STEP, "Escreva o passo %s", "Write step %s") \
    X(S_NW_WRITE, "Escreva a sua parte em %s: o código ainda é o do começo.", "Write your part in %s: the code is still the first one.") \
    X(S_NW_REPAIR, "Ache e conserte o defeito: o programa ainda é o que veio.", "Find and fix the fault: the program is still the one you were given.") \
    X(S_NW_CHEAPER, "Deixe o programa mais barato: ele ainda é o que veio.", "Make the program cheaper: it is still the one you were given.") \
    X(S_NW_WRITE_WHY, "o resto já está pronto e só espera essa parte.", "the rest is ready and only waits for that part.") \
    X(S_NW_REPAIR_WHY, "F5 roda o programa como está e mostra em que linha ele falha.", "F5 runs the program as it is and shows the line where it fails.") \
    X(S_NW_RUN_CHECK, "F5 não apontar mais erro.", "F5 finds no more mistakes.") \
    X(S_NW_FIX, "Corrija a linha %d: %s", "Fix line %d: %s") \
    X(S_NW_FIX_FILE, "Corrija %s, linha %d: %s", "Fix %s, line %d: %s") \
    X(S_NW_FIX_WHY, "o compilador monta o programa inteiro; com um erro, nada roda.", "the compiler builds the whole program; with one mistake, nothing runs.") \
    X(S_NW_FIX_CHECK, "o ✗ sumir da linha, logo depois que você parar de digitar.", "the ✗ leaves the line, just after you stop typing.") \
    X(S_NW_UNTESTED, "o código mudou e ainda não rodou. F5 testa.", "the code changed and has not run yet. F5 tests it.") \
    X(S_NW_NOT_RUN, "ainda não rodou. F5 testa.", "it has not run yet. F5 tests it.") \
    X(S_NW_PASSED_BEFORE, "antes da última mudança passava. F5 confere de novo.", "it passed before your last change. F5 checks it again.") \
    X(S_NW_CASE_IN, "com %s, a saída for \"%s\".", "with %s, the output is \"%s\".") \
    X(S_NW_CASE, "a saída for \"%s\".", "the output is \"%s\".") \
    X(S_NW_DRAWING, "o desenho sair igual, espaço por espaço: são %d linhas.", "the drawing matches, space by space: it has %d lines.") \
    X(S_NW_DRAWING_IN, "com %s, o desenho sair igual, espaço por espaço: são %d linhas.", "with %s, the drawing matches, space by space: it has %d lines.") \
    X(S_NW_EMPTY_OUT, "com %s, nada for impresso.", "with %s, nothing is printed.") \
    X(S_NW_GOT, "caso %d de %d%s%s: na linha %d da saída era para ser \"%s\" e veio \"%s\".", \
                "case %d of %d%s%s: on output line %d it should be \"%s\" and it was \"%s\".") \
    X(S_NW_WITH, ", com ", ", with ") \
    X(S_NW_NOTHING, "nada", "nothing") \
    X(S_NW_STOPPED, "parou na linha %d: %s", "it stopped on line %d: %s") \
    X(S_NW_PASSING, "%d de %d casos certos.", "%d of %d cases right.") \
    X(S_NW_FIRST_WHY, "o primeiro caso é pequeno: dá para fazer a conta no papel e comparar.", "the first case is small: you can work it out on paper and compare.") \
    X(S_NW_EMPTY_WHY, "sem itens, o laço não dá nenhuma volta: vale o valor inicial.", "with no items, the loop never turns: what counts is the starting value.") \
    X(S_NW_ALL_WHY, "os casos mudam as entradas: uma resposta decorada não passa.", "the cases change the inputs: an answer learned by heart does not pass.") \
    X(S_NW_ALL_CHECK, "F5 mostrar todos os casos certos.", "F5 shows every case right.") \
    X(S_NW_READ, "Leia as entradas com ler(): cada chamada traz a próxima.", "Read the inputs with ler(): each call brings the next one.") \
    X(S_NW_READ_SEEN, "não há nenhum ler() no código.", "there is no ler() in the code.") \
    \
    X(S_NW_ND_VARIABLE, "guarde a conta numa variável e mostre-a com %d.", "keep the sum in a variable and show it with %d.") \
    X(S_NW_ND_HEADER, "o #include do cabeçalho traz as declarações que faltam.", "the header's #include brings the missing declarations.") \
    X(S_NW_ND_HEAP, "peça a memória com malloc ou calloc: o tamanho só se sabe rodando.", "ask for memory with malloc or calloc: the size is only known while running.") \
    X(S_NW_ND_GROWTH, "o bloco precisa crescer conforme os dados chegam.", "the block has to grow as the data arrives.") \
    X(S_NW_ND_THREAD, "dê o trabalho a uma thread com thrd_create.", "give the work to a thread with thrd_create.") \
    X(S_NW_ND_THREADS, "divida o trabalho entre duas threads.", "split the work between two threads.") \
    X(S_NW_ND_BITS, "use os operadores de bits: &, |, ^, ~, << e >>.", "use the bit operators: &, |, ^, ~, << and >>.") \
    X(S_NW_ND_CALLBACK, "chame a função pelo ponteiro que a guarda.", "call the function through the pointer that holds it.") \
    X(S_NW_ND_NO_PUN, "copie os bytes com memcpy em vez de converter o ponteiro.", "copy the bytes with memcpy instead of converting the pointer.") \
    X(S_NW_ND_FREESTANDING, "o kernel não tem biblioteca: nada de printf, malloc ou ler().", "the kernel has no library: no printf, malloc or ler().") \
    X(S_NW_ND_MISSING, "ainda não aparece no código.", "it is not in the code yet.") \
    X(S_NW_ND_THERE, "já está no código. Falta rodar com F5.", "it is in the code. Now run it with F5.") \
    \
    X(S_NW_C_VARIABLES, "uma variável dá nome a um valor, para usar e mudar depois.", "a variable names a value, to use and change later.") \
    X(S_NW_C_CONDITIONS, "o if escolhe o que roda; confira também o que acontece no limite.", "an if chooses what runs; check what happens at the limit too.") \
    X(S_NW_C_LOOPS, "um laço faz a mesma conta quantas vezes a entrada pedir.", "a loop does the same sum as many times as the input asks.") \
    X(S_NW_C_FUNCTIONS, "uma função recebe valores e devolve um só; quem chama decide o que fazer.", "a function takes values and returns one; the caller decides what to do with it.") \
    X(S_NW_C_ARRAYS, "um vetor de n casas vai do índice 0 ao n - 1.", "an array of n cells goes from index 0 to n - 1.") \
    X(S_NW_C_POINTERS, "p diz onde o valor está; *p lê ou muda o valor que está lá.", "p says where the value is; *p reads or changes the value there.") \
    X(S_NW_C_HEAP, "o que malloc entrega é seu até o free: um para cada bloco.", "what malloc gives is yours until free: one for each block.") \
    X(S_NW_C_STRUCTURES, "uma struct junta campos que andam juntos; por valor, ela é copiada.", "a struct keeps together fields that belong together; by value, it is copied.") \
    X(S_NW_C_ALGORITHMS, "diga o que continua verdade a cada volta, e o laço se explica.", "say what stays true on every turn, and the loop explains itself.") \
    X(S_NW_C_THREADS, "duas threads no mesmo valor precisam de um mutex, ou de valores separados.", "two threads on the same value need a mutex, or separate values.") \
    X(S_NW_C_BITS, "cada bit é uma casa: a máscara escolhe quais você lê ou muda.", "each bit is a cell: the mask chooses which ones you read or change.") \
    X(S_NW_C_CALLBACKS, "um ponteiro para função deixa outro código escolher o que chamar.", "a pointer to a function lets other code choose what to call.") \
    X(S_NW_C_DATA, "dados usados juntos ficam lado a lado na memória e custam menos.", "data used together sits side by side in memory and costs less.") \
    \
    X(S_NW_PREDICT_SEEN, "sua resposta \"%s\" não foi a da máquina.", "your answer \"%s\" was not the machine's.") \
    X(S_NW_PREDICT_WHY, "prever obriga a ler linha por linha; a máquina só confirma.", "predicting makes you read line by line; the machine only confirms.") \
    X(S_NW_PREDICT_CHECK, "sua resposta for igual ao que a RatVM vê. Enter confere.", "your answer matches what the RatVM sees. Enter checks it.") \
    X(S_NW_WALK_WHY, "ver cada bloco nascer e sumir mostra o que o código só descreve.", "seeing each block appear and go shows what the code only describes.") \
    X(S_NW_WALK_CHECK, "F5 rodar e PgDn chegar ao último passo.", "F5 runs it and PgDn reaches the last step.") \
    X(S_NW_COST, "custa %d; o limite é %d.", "it costs %d; the limit is %d.") \
    X(S_NW_COST_WHY, "a resposta já está certa: agora conta quanto ela gasta.", "the answer is right already: now what it spends counts.") \
    X(S_NW_COST_CHECK, "o custo ficar em %d ou menos.", "the cost is %d or less.") \
    X(S_NW_LEAK_WHY, "bloco sem free continua ocupado até o programa acabar.", "a block without free stays taken until the program ends.") \
    X(S_NW_LEAK_CHECK, "o fim do programa não deixar nenhum bloco no heap.", "the end of the program leaves no block in the heap.") \
    \
    X(S_NW_WORDS_SEEN, "falta no código: %s", "not in the code yet: %s") \
    X(S_NW_WORDS_ALL, "todas já estão no código.", "all of them are in the code.") \
    X(S_NW_WORDS_CHECK, "cada uma aparecer no programa. Ctrl+Espaço completa o nome.", "each one is in the program. Ctrl+Space completes the name.") \
    X(S_NW_DRILL_SEEN, "situação %d: %s", "situation %d: %s") \
    X(S_NW_DRILL_WHY, "cada situação muda o quadro; o programa tem de decidir bem em todas.", "each situation changes the board; the program must decide well in all of them.") \
    X(S_NW_DRILL_CHECK, "F5 mostrar as %d situações certas.", "F5 shows the %d situations right.") \
    \
    X(S_NW_FIELD_WRITE, "Escreva a decisão do rato: o código ainda é o inicial.", "Write the rat's decision: the code is still the first one.") \
    X(S_NW_FIELD_WHY, "o jogo chama esta função uma vez por turno, para cada rato.", "the game calls this function once a turn, for each rat.") \
    X(S_NW_FIELD_CHECK, "a etiqueta ao lado da linha deixar de dizer que falta. F7 joga um turno.", "the label beside the line no longer says it is to do. F7 plays a turn.") \
    X(S_NW_FIX_ARENA_CHECK, "o erro sumir do painel de compilação. F5 compila.", "the mistake leaves the build panel. F5 builds.") \
    X(S_NW_STILL, "Nenhum turno rodou ainda. F7 joga um.", "No turn has run yet. F7 plays one.") \
    X(S_NW_RAT, "o rato %d está em (%d, %d) e leva %d de %d.", "rat %d is at (%d, %d) and carries %d of %d.") \
    X(S_NW_TO_NEST, " Ninho em (%d, %d): %s.", " Nest at (%d, %d): %s.") \
    X(S_NW_TO_CRUMBS, " Migalhas mais perto em (%d, %d): %s.", " Nearest crumbs at (%d, %d): %s.") \
    X(S_NW_TO_MARK, " Marca em (%d, %d): %s.", " Mark at (%d, %d): %s.") \
    X(S_NW_TO_BUG, " Inseto mais perto em (%d, %d): %s.", " Nearest bug at (%d, %d): %s.") \
    X(S_NW_NO_CRUMBS, " Nenhuma migalha à vista.", " No crumbs in sight.") \
    X(S_NW_NO_MARK, " A marca ainda está escondida na névoa.", " The mark is still hidden in the fog.") \
    X(S_NW_NO_BUG, " Nenhum inseto à vista.", " No bug in sight.") \
    X(S_NW_BREATH, " Fôlego: %d.", " Breath: %d.") \
    X(S_NW_EAST, "%d a leste", "%d east") \
    X(S_NW_WEST, "%d a oeste", "%d west") \
    X(S_NW_SOUTH, "%d ao sul", "%d south") \
    X(S_NW_NORTH, "%d ao norte", "%d north") \
    X(S_NW_AND, " e ", " and ") \
    X(S_NW_HERE, "ele está nela", "it is there") \
    X(S_NW_STEP_WHY, "move(direção) pede um passo, e cada rato faz uma ação por turno.", "move(direction) asks for one step, and each rat acts once a turn.") \
    X(S_NW_STEP_CHECK, "o rato mudar de casa no mapa.", "the rat changes place on the map.") \
    X(S_NW_GATHER_WHY, "gather só alcança a casa ao lado: some as distâncias em x e em y até dar 1.", "gather only reaches the next cell: add the distances in x and y until they make 1.") \
    X(S_NW_GATHER_CHECK, "a carga do rato passar de 0.", "the rat's load goes above 0.") \
    X(S_NW_DELIVER_WHY, "o que está na bochecha ainda não conta: só o que chega ao ninho.", "what is in the cheeks does not count yet: only what reaches the nest does.") \
    X(S_NW_DELIVER_CHECK, "o placar do ninho passar de 0.", "the nest's score goes above 0.") \
    X(S_NW_BITE_WHY, "attack(direção) só acerta quem está na casa ao lado.", "attack(direction) only hits what is in the next cell.") \
    X(S_NW_BITE_CHECK, "a vida do inseto cair.", "the bug's health drops.") \
    X(S_NW_GOAL_WHY, "o mesmo programa repete a decisão todo turno: ele precisa saber recomeçar.", "the same program decides again every turn: it has to know how to start over.") \
    X(S_NW_REACH_CHECK, "um rato pisar na marca antes do turno %d.", "a rat steps on the mark before turn %d.") \
    X(S_NW_GOAL_CHECK, "o placar chegar a %d até o turno %d. Faltam %d.", "the score reaches %d by turn %d. %d to go.") \
    X(S_NW_LOST, "a partida acabou no turno %d com %d de %d.", "the match ended on turn %d with %d of %d.") \
    X(S_NW_LOST_WASTE, " O que mais custou: %s, %d vezes.", " What cost the most: %s, %d times.") \
    X(S_NW_SCORE, "Pontos %d a %d · turno %d/%d", "Points %d to %d · turn %d/%d") \
    X(S_NW_COLONY, "%d ratos, %d bytes no ninho, turno %d de %d.", "%d rats, %d bytes in the nest, turn %d of %d.") \
    X(S_NW_AHEAD, " Você está %d pontos à frente.", " You are %d points ahead.") \
    X(S_NW_BEHIND, " Você está %d pontos atrás.", " You are %d points behind.") \
    X(S_NW_LEVEL, " Os dois lados estão empatados.", " Both sides are level.") \
    X(S_NW_BATTLE_WHY, "bytes, ratos, obras e etapas viram pontos no fim.", "bytes, rats, works and stages become points in the end.") \
    X(S_NW_BATTLE_CHECK, "o turno %d chegar com você à frente, ou o ninho rival cair.", "turn %d comes with you ahead, or the rival nest falls.") \
    X(S_NW_RECRUIT_WHY, "cada operário a mais colhe todo turno, mas também cobra manutenção.", "each extra worker gathers every turn, but also costs upkeep.") \
    X(S_NW_DEBT_WHY, "a dívida corta os passos de RatVM que cada rato tem para pensar.", "debt cuts the RatVM steps each rat has to think with.") \
    X(S_NW_RECRUIT_CHECK, "a população da colônia aumentar.", "the colony's population grows.") \
    X(S_NW_DEBT_CHECK, "a dívida voltar a 0.", "the debt goes back to 0.")

#endif
