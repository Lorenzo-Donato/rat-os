#ifndef RATOS_STRINGS_NOW_H
#define RATOS_STRINGS_NOW_H

/* What to do now, read from the player's text and from the last run. */
#define RATOS_STRINGS_NOW(X) \
    X(S_NW_TITLE, "AGORA", "NOW") \
    X(S_NW_HOW, "Como: %s", "How: %s") \
    X(S_SG_CELLS, "casas visitadas: %d de %d", "cells visited: %d of %d") \
    X(S_SG_GATHERED, "bytes colhidos: %d de %d", "bytes gathered: %d of %d") \
    X(S_SG_STORED, "bytes no ninho: %d de %d", "bytes in the nest: %d of %d") \
    X(S_SG_BEATEN, "inimigos vencidos: %d de %d", "enemies beaten: %d of %d") \
    X(S_SG_STAGES, "etapas: %d de %d", "stages: %d of %d") \
    X(S_SG_RATS, "ratos: %d de %d", "rats: %d of %d") \
    X(S_SG_SOLDIERS, "soldados: %d de %d", "soldiers: %d of %d") \
    X(S_SG_WORKS, "obras prontas: %d de %d", "works finished: %d of %d") \
    X(S_SG_NOTES, "números no mural: %d de %d", "numbers on the board: %d of %d") \
    X(S_SG_WOOD, "madeira no ninho: %d de %d", "wood in the nest: %d of %d") \
    X(S_SG_PACKED, "maior número do mural: %d de %d", "largest number on the board: %d of %d") \
    X(S_NW_COUNTING, "‹ %s", "‹ %s") \
    X(S_NW_COUNTING_SHORT, "‹ %d/%d", "‹ %d/%d") \
    X(S_NW_SHOW, "Jogue até o TODO dar resultado. Agora, %s.", "Play until the TODO brings its result. Now, %s.") \
    X(S_NW_SHOW_HOW, "Ctrl+P joga mais turnos. Se o número não subir, reveja a condição que você escreveu.", "Ctrl+P plays more turns. If the number does not grow, look again at the condition you wrote.") \
    X(S_NW_TODO_DONE, "TODO feito! %s. Próximo: %s", "TODO done! %s. Next: %s") \
    X(S_NW_FILL, "Encha a colônia: %d de %d ratos.", "Fill the colony: %d of %d rats.") \
    X(S_NW_FILL_HOW, "Um rato novo custa %d bytes, e há %d no ninho. Peça recruit() sempre que os bytes derem.", "A new rat costs %d bytes, and the nest has %d. Ask for recruit() whenever the bytes are enough.") \
    X(S_NW_FILL_CHECK, "não sobrar vaga na colônia.", "the colony has no room left.") \
    X(S_NW_BUILD, "Gaste os bytes parados: erga uma fazenda.", "Spend the idle bytes: put up a farm.") \
    X(S_NW_BUILD_HOW, "Escolha um rato sem carga. Se affordable(FARM) e a casa ao lado estiver livre, ele chama build(d, FARM). Depois, repete na mesma casa enquanto work_left(x, y) for maior que 0.", "Pick a rat with no load. If affordable(FARM) and the cell beside it is free, it calls build(d, FARM). Then it repeats on the same cell while work_left(x, y) is above 0.") \
    X(S_NW_BUILD_SEEN, "%d bytes parados no ninho, e nenhuma obra pronta.", "%d idle bytes in the nest, and no work finished.") \
    X(S_NW_BUILD_CHECK, "uma obra sua ficar pronta.", "one of your works is finished.") \
    X(S_NW_BUILD_WHY, "no placar, byte parado vale metade; a fazenda vale o preço dela e ainda rende bytes.", "in the score, an idle byte counts half; a farm counts its price and still yields bytes.") \
    X(S_NW_LEAD, "Passe à frente do rival: %d a %d.", "Get ahead of the rival: %d to %d.") \
    X(S_NW_LEAD_HOW, "Os pontos vêm dos ratos vivos, das obras prontas e do que está no ninho. A página O que aconteceu mostra onde a colônia perde.", "Points come from living rats, finished works and what is in the nest. The What happened page shows where the colony loses.") \
    X(S_NW_LEAD_CHECK, "o seu placar ficar maior que o dele.", "your score is higher than theirs.") \
    X(S_NW_FORWARD, "Siga em frente: %s", "Go on: %s") \
    X(S_NW_SKIPPED, "‹ ainda não rodou", "‹ has not run yet") \
    X(S_NW_PARTLY, "‹ rodou em parte", "‹ ran in part") \
    X(S_NW_RAN, "‹ rodou", "‹ it ran") \
    X(S_NW_SKIPPED_SHORT, "‹ não rodou", "‹ not run") \
    X(S_NW_PARTLY_SHORT, "‹ em parte", "‹ in part") \
    X(S_NW_TRY, "Teste o que você escreveu.", "Try what you wrote.") \
    X(S_NW_TRY_HOW, "F5 compila; depois, Ctrl+P roda e F7 anda um turno.", "F5 builds; then Ctrl+P runs, and F7 plays one turn.") \
    X(S_NW_TRY_SEEN, "nenhum turno foi jogado com este código.", "no turn was played with this code.") \
    X(S_NW_TRY_CHECK, "a marca ao lado do TODO começar a contar.", "the label beside the TODO starts to count.") \
    X(S_NW_MISSED, "Descubra por que o que você escreveu ainda não rodou.", "Find out why what you wrote has not run yet.") \
    X(S_NW_MISSED_HOW, "Confira se esse trecho está numa função que o jogo chama e se nenhum return acontece antes dele.", "Check that it is in a function the game calls, and that no return comes before it.") \
    X(S_NW_MISSED_SEEN, "os turnos passaram, e nenhuma linha dali foi executada.", "turns went by, and no line of it was reached.") \
    X(S_NW_IDLE, "Descubra por que a linha %d ainda não rodou.", "Find out why line %d has not run yet.") \
    X(S_NW_IDLE_HOW, "Mostre com printf() os valores da condição que vem antes e veja no F3 qual deles falta.", "Show the values of the condition before it with printf(), and see in F3 which one falls short.") \
    X(S_NW_IDLE_SEEN, "o resto rodou, mas a condição antes dessa linha ainda não foi verdadeira.", "the rest ran, but the condition before that line was never true yet.") \
    X(S_NW_LOSING, "Pare de perder turnos com \"%s\": foram %d, nos últimos %d turnos.", "Stop losing turns to \"%s\": %d of them, in the last %d turns.") \
    X(S_NW_LOSING_CHECK, "esse número parar de subir nos próximos turnos.", "that number stops growing over the next turns.") \
    X(S_NW_LOSING_WHY, "um rato que perde o turno não colhe nem entrega.", "a rat that loses its turn neither gathers nor delivers.") \
    X(S_NW_CALLED, "quem pede é %s(), que parou em %s:%d. No bot.c, ela é chamada nas linhas", "it comes from %s(), which stopped at %s:%d. In bot.c, it is called on lines") \
    X(S_NW_BREATHS, "fôlego agora:", "breath now:") \
    X(S_NW_VALUES, "na última vez, %s.", "the last time, %s.") \
    X(S_NW_DEBT_HOW, "Entregue mais bytes antes de recrutar ou construir: a manutenção é cobrada a cada poucos turnos.", "Deliver more bytes before recruiting or building: upkeep is charged every few turns.") \
    X(S_NW_RECRUIT_HOW, "Em on_colony_turn(), peça recruit() quando houver vaga e bytes para o preço.", "In on_colony_turn(), ask for recruit() when there is room, and bytes for the price.") \
    X(S_WA_CELL, "Antes de andar, olhe a casa com look(). Se não for chão livre, escolha outra direção.", "Look at the cell with look() before walking. If it is not free floor, choose another direction.") \
    X(S_WA_TARGET, "Olhe de novo o alvo no mesmo turno em que vai agir, e só peça se ele ainda estiver ao lado.", "Look at the target again in the turn you act, and only ask if it is still beside the rat.") \
    X(S_WA_LOAD, "Pergunte pela carga antes: my_cargo() e cargo_max() dizem se ainda cabe algo ou se há o que entregar.", "Ask about the load first: my_cargo() and cargo_max() tell if there is room, or something to deliver.") \
    X(S_WA_TIRED, "Não precisa mudar: quem fica sem fôlego descansa nesse turno e ganha 4, o mesmo que com stay(). Só rende mais descansar ao lado de um INN ou fazer viagens curtas.", "Nothing has to change: a rat out of breath rests in that turn and gets 4, the same as with stay(). Only resting beside an INN, or shorter trips, gives more.") \
    X(S_WA_MEANS, "Confira o que falta antes de pedir: preço, estoque, vaga ou obra. Só faça o pedido quando a condição valer.", "Check what is missing before asking: price, stock, room or building. Only ask when the condition holds.") \
    X(S_WA_TRADE, "Pergunte my_kind() antes e dê a cada classe só o que ela sabe fazer.", "Ask my_kind() first, and give each class only what it can do.") \
    X(S_WA_STUNNED, "Veja no F3 o turno anterior desse rato: ali está o erro, o excesso de passos ou a armadilha que o parou.", "See the turn before of that rat in F3: there is the error, the excess of steps or the trap that stopped it.") \
    X(S_WA_PATTERN, "Só lance o feitiço quando os ratos já estiverem na formação que ele pede: formed() confere.", "Only cast the spell when the rats already stand in its formation: formed() checks it.") \
    X(S_WA_CHARGE, "Compare charge() com spell_price() e espere juntar a carga antes de lançar.", "Compare charge() with spell_price(), and wait for the charge before casting.") \
    X(S_WA_SPELL, "Pergunte spell() antes: enquanto esse feitiço durar, dê outra tarefa ao rato.", "Ask spell() first: while that spell lasts, give the rat another job.") \
    X(S_WA_RESTING, "Faça o rato descansar fora do caminho dos outros, ou contorne quem está parado.", "Have the rat rest out of the way of the others, or go around the one that stands still.") \
    X(S_WA_WORKING, "Divida os alvos: com share() e shared(), cada rato avisa qual escolheu, e o próximo escolhe outro.", "Split the targets: with share() and shared() each rat tells which one it chose, and the next takes another.") \
    X(S_WA_QUEUE, "Mande os ratos por caminhos ou para alvos diferentes; my_id() ajuda a separar uns dos outros.", "Send the rats by different ways or to different targets; my_id() helps to tell them apart.") \
    X(S_WA_RACE, "Combine quem passa primeiro: o rato avisa com share() a casa que vai ocupar, e o outro espera ou desvia.", "Agree on who goes first: a rat tells with share() the cell it will take, and the other waits or goes around.") \
    X(S_WA_FOE, "Decida antes de andar: com um inimigo ao lado, ataque, contorne ou recue.", "Decide before walking: with an enemy beside it, attack, go around or fall back.") \
    X(S_WA_BACK, "Guarde o destino ou a última direção com remember() e só troque quando chegar ou ficar sem caminho.", "Keep the goal or the last direction with remember(), and only change it on arrival or with no way on.") \
    X(S_WA_EMPTY, "Confira quanto resta no depósito e mande só os ratos que cabem ali.", "Check how much is left in the deposit, and send only as many rats as it is enough for.") \
    X(S_WA_IDLE, "Faça todo caminho do código terminar em uma ação. Se nada servir, peça stay().", "Make every way through the code end in an action. If none fits, ask for stay().") \
    X(S_WA_FAULT, "Mostre com printf() os valores usados nessa linha e veja no F3 qual deles não era o esperado.", "Show the values of that line with printf(), and see in F3 which one was not what you expected.") \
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
