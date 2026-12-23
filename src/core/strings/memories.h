#ifndef RATOS_STRINGS_MEMORIES_H
#define RATOS_STRINGS_MEMORIES_H

/* Rat Memories: the archive, its exercises and the Memory Sandbox. */
#define RATOS_STRINGS_MEMORIES(X) \
    X(S_MR_TITLE, "RAT MEMORIES", "RAT MEMORIES") \
    X(S_MR_MOTTO, "Cada byte conta uma história.", "Every byte tells a story.") \
    X(S_MR_CHAPTER, "CAPÍTULO %02d — %s", "CHAPTER %02d — %s") \
    X(S_MR_EXERCISE, "Exercício %s — %s", "Exercise %s — %s") \
    X(S_MR_LEARN, "APRENDER", "LEARN") \
    X(S_MR_PREDICT, "PREVER", "PREDICT") \
    X(S_MR_REPAIR, "CONSERTAR", "REPAIR") \
    X(S_MR_BUILD, "CONSTRUIR", "BUILD") \
    X(S_MR_OPTIMIZE, "OTIMIZAR", "OPTIMIZE") \
    X(S_MR_LEARN_HOW, "Rode o exemplo e acompanhe a memória até o último passo.", \
                      "Run the example and follow the memory to the last step.") \
    X(S_MR_PREDICT_HOW, "Leia o programa e responda antes de ele rodar.", "Read the program and answer before it runs.") \
    X(S_MR_REPAIR_HOW, "Há um erro de memória neste programa. Ache e conserte.", \
                       "There is a memory mistake in this program. Find it and fix it.") \
    X(S_MR_BUILD_HOW, "Escreva o que falta. Há mais de uma resposta certa.", "Write what is missing. More than one answer is right.") \
    X(S_MR_OPTIMIZE_HOW, "O programa está certo, e gasta demais. A RatVM mede.", "The program is right, and spends too much. The RatVM measures.") \
    /* --- the archive --- */ \
    X(S_MR_ARCHIVE, "ARQUIVO · %d/%d", "ARCHIVE · %d/%d") \
    X(S_MR_SECTOR, "SETOR %02d", "SECTOR %02d") \
    X(S_MR_LORE, "Embaixo da cidade há um arquivo onde os ratos guardam lembranças em celas de memória. Cada capítulo recupera um setor.", \
                 "Under the city there is an archive where the rats keep memories in memory cells. Each chapter brings a sector back.") \
    X(S_MR_RECOVERED, "Setor recuperado.", "Sector recovered.") \
    X(S_MR_PROGRESS, "%d de %d lembranças recuperadas", "%d of %d memories recovered") \
    X(S_MR_SEALED, "Outros %d setores continuam lacrados.", "Another %d sectors are still sealed.") \
    X(S_MR_FREE, "Nada aqui depende da campanha: comece por onde quiser.", "Nothing here depends on the campaign: start where you like.") \
    X(S_MR_BEST, "Seu melhor: %d pedido(s) ao heap.", "Your best: %d heap request(s).") \
    X(S_MR_BEST_STEPS, "Seu melhor: %d passos da RatVM.", "Your best: %d RatVM steps.") \
    X(S_MR_HELP_ARCHIVE, "↑↓ escolhe  PgUp/PgDn capítulo  Enter abre  F1 teoria  F8 próximo  S sandbox  F9 manual  ESC sai", \
                         "↑↓ choose  PgUp/PgDn chapter  Enter opens  F1 theory  F8 next  S sandbox  F9 handbook  ESC leaves") \
    X(S_MR_HELP_ARCHIVE_THEORY, "PgUp/PgDn rolam  ↑↓ outro capítulo  F1 ou ESC fecha a teoria", \
                                "PgUp/PgDn scroll  ↑↓ another chapter  F1 or ESC closes the theory") \
    X(S_MR_NEWER, "Este progresso foi gravado por um RatOS mais novo. Ele fica guardado, e nada novo será gravado por cima.", \
                  "This progress was saved by a newer RatOS. It is kept, and nothing new will be written over it.") \
    X(S_MR_NOT_KEPT, "Não consegui gravar o progresso. Veja se há espaço em disco.", \
                     "The progress could not be saved. Check the disk space.") \
    /* --- an exercise --- */ \
    X(S_MR_TABS, "F1 Teoria · F2 Editor · F3 Memória · F4 Depurador", "F1 Theory · F2 Editor · F3 Memory · F4 Debugger") \
    X(S_MR_WIN_THEORY, "TEORIA", "THEORY") \
    X(S_MR_WIN_HEAP, "INSPETOR DE HEAP", "HEAP INSPECTOR") \
    X(S_MR_WIN_MISSION, "MISSÃO", "MISSION") \
    X(S_MR_WIN_MEMORY, "MEMÓRIA", "MEMORY") \
    X(S_MR_WIN_DEBUG, "DEPURADOR", "DEBUGGER") \
    X(S_MR_ALLOCATED, "Alocado", "Allocated") \
    X(S_MR_BLOCKS, "Blocos", "Blocks") \
    X(S_MR_ERRORS, "Erros", "Errors") \
    X(S_MR_PEAK, "Pico", "Peak") \
    X(S_MR_REQUESTS, "Pedidos", "Requests") \
    X(S_MR_STEP, "Passo", "Step") \
    X(S_MR_END, "fim", "end") \
    X(S_MR_HEAP_EMPTY, "F5 roda o programa e mostra aqui o que ele fez com o heap.", \
                       "F5 runs the program and shows here what it did to the heap.") \
    X(S_MR_HEAP_HIDDEN, "Fechado até a sua primeira resposta.", "Closed until your first answer.") \
    X(S_MR_OLD, "O código mudou: F5 mede de novo.", "The code changed: F5 measures again.") \
    X(S_MR_TESTED, "Como a missão testa", "How the mission tests it") \
    X(S_MR_HINT, "Dica", "Hint") \
    X(S_MR_WHY, "Quando escolher", "When to choose it") \
    X(S_MR_DONE, "Lembrança recuperada", "Memory recovered") \
    X(S_MR_FAILED, "Ainda não", "Not yet") \
    X(S_MR_EXPENSIVE, "Certo, mas caro", "Right, but expensive") \
    X(S_MR_EXPENSIVE_TEXT, "O pior caso fez %d pedidos ao heap. O limite é %d.", "The worst case made %d heap requests. The limit is %d.") \
    X(S_MR_LIMIT, "Limite: %d pedido(s) ao heap por execução, contando malloc, calloc e realloc.", \
                  "Limit: %d heap request(s) per run, counting malloc, calloc and realloc.") \
    X(S_MR_EXPENSIVE_STEPS, "O caso médio levou %d passos da RatVM. O limite é %d.", "The average case took %d RatVM steps. The limit is %d.") \
    X(S_MR_LIMIT_STEPS, "Limite: %d passos da RatVM no caso médio, com os da prova incluídos.", \
                        "Limit: %d RatVM steps in the average case, the trial's own included.") \
    X(S_MR_WALK, "Agora acompanhe", "Now follow it") \
    X(S_MR_WALK_TEXT, "Rodou sem erros. Use PgDn para ver a memória mudar, passo a passo, até o fim.", \
                      "It ran with no errors. Use PgDn to watch the memory change, step by step, to the end.") \
    X(S_MR_WALKED, "Lembrança recuperada. F2 mostra a conclusão.", "Memory recovered. F2 shows the conclusion.") \
    X(S_MR_OUTPUT, "Saída", "Output") \
    X(S_MR_ASK_OUTPUT, "O que o programa imprime?", "What does the program print?") \
    X(S_MR_ASK_LINE, "Em que linha a RatVM para o programa?", "On which line does the RatVM stop the program?") \
    X(S_MR_ASK_PEAK, "Quantos bytes ficam alocados ao mesmo tempo, no máximo?", "How many bytes are allocated at the same time, at most?") \
    X(S_MR_ASK_LEAKED, "Quantos bytes continuam alocados quando ele termina?", "How many bytes are still allocated when it ends?") \
    X(S_MR_GUESS, "Sua resposta:", "Your answer:") \
    X(S_MR_GUESS_EMPTY, "Digite uma resposta antes de rodar.", "Type an answer before running.") \
    X(S_MR_OTHER_GUESS, "A máquina diz outra coisa", "The machine says otherwise") \
    X(S_MR_OTHER_GUESS_TEXT, "O programa rodou, e o resultado não é \"%s\". Siga a memória no F3 ou no F4, conte de novo e responda outra vez.", \
                             "The program ran, and the result is not \"%s\". Follow the memory in F3 or F4, count again and answer once more.") \
    X(S_MR_MACHINE_SAYS, "Resposta da máquina: %s", "The machine's answer: %s") \
    X(S_MR_FIRST_GUESS, "Responda primeiro: ver a memória agora contaria o final.", "Answer first: seeing the memory now would give the ending away.") \
    X(S_MR_RUN_FIRST, "Rode com F5 antes: ainda não há o que mostrar.", "Run it with F5 first: there is nothing to show yet.") \
    X(S_MR_NO_CHANGES, "Esta execução não mexeu no heap.", "This run did not touch the heap.") \
    X(S_MR_EVENT, "l.%-3d %+5d B  bloco %+d  total %d B", "l.%-3d %+5d B  block %+d  total %d B") \
    X(S_MR_EVENT_MOVE, "l.%-3d %+5d B  mudou     total %d B", "l.%-3d %+5d B  resized   total %d B") \
    X(S_MR_EVENTS, "O que mudou no heap (%d)", "What changed in the heap (%d)") \
    X(S_MR_VARIABLES, "Variáveis neste passo", "Variables at this step") \
    X(S_MR_CALLS, "Pilha: %s", "Stack: %s") \
    X(S_MR_HELP_EDITOR, "F5 roda  F6 dica  F8 próximo  Ctrl+R recomeça  PgUp/PgDn missão  F10 foco  ESC arquivo", \
                        "F5 run  F6 hint  F8 next  Ctrl+R start over  PgUp/PgDn mission  F10 focus  ESC archive") \
    X(S_MR_HELP_PREDICT, "Digite a resposta  Enter confere  F6 dica  F8 próximo  ↑↓ código  ESC arquivo", \
                         "Type the answer  Enter checks  F6 hint  F8 next  ↑↓ code  ESC archive") \
    X(S_MR_HELP_STEPS, "PgUp/PgDn passo  Ctrl+J próxima mudança  Ctrl+Shift+J anterior  F5 roda  ESC editor", \
                       "PgUp/PgDn step  Ctrl+J next change  Ctrl+Shift+J previous  F5 run  ESC editor") \
    X(S_MR_HELP_THEORY, "PgUp/PgDn ou ↑↓ rolam  F2 volta ao código  ESC editor", "PgUp/PgDn or ↑↓ scroll  F2 back to the code  ESC editor") \
    X(S_MR_LAST, "Era o último exercício em aberto. O arquivo inteiro respira.", "That was the last open exercise. The whole archive breathes.") \
    X(S_MR_LEAVE_UNSAVED, "O código não foi salvo. Repita a tecla para sair mesmo assim.", \
                          "The code was not saved. Press the key again to leave anyway.") \
    /* --- the sandbox --- */ \
    X(S_MR_LAB, "Memory Sandbox", "Memory Sandbox") \
    X(S_MR_LAB_ABOUT, "Os mesmos pedidos, atendidos por seis alocadores, sobre 1024 bytes. Aloque, libere e veja onde cada bloco cai.", \
                      "The same requests, served by six allocators, over 1024 bytes. Allocate, free and see where each block lands.") \
    X(S_MR_LAB_MODEL, "Modelos simplificados: não são o malloc da glibc nem o jemalloc, e os blocos não têm cabeçalho.", \
                      "Simplified models: they are not glibc's malloc nor jemalloc, and the blocks have no header.") \
    X(S_MR_LAB_MALLOC, " malloc ", " malloc ") \
    X(S_MR_LAB_ARENA, " Arena ", " Arena ") \
    X(S_MR_LAB_STACK, " Pilha ", " Stack ") \
    X(S_MR_LAB_POOL, " Pool ", " Pool ") \
    X(S_MR_LAB_BUDDY, " Buddy ", " Buddy ") \
    X(S_MR_LAB_CLASSES, " Classes ", " Classes ") \
    X(S_MR_LAB_USED, "Em uso", "In use") \
    X(S_MR_LAB_FREE, "Disponível", "Available") \
    X(S_MR_LAB_BLOCKS, "Blocos ativos", "Active blocks") \
    X(S_MR_LAB_GAP, "Maior espaço livre", "Largest free gap") \
    X(S_MR_LAB_FRAG, "Fragmentação", "Fragmentation") \
    X(S_MR_LAB_WASTE, "Sobra nos blocos", "Waste inside blocks") \
    X(S_MR_LAB_REFUSED, "Pedidos recusados", "Refused requests") \
    X(S_MR_LAB_MAP, "MEMÓRIA · cada quadro vale 4 bytes", "MEMORY · each square is 4 bytes") \
    X(S_MR_LAB_STATE, "SITUAÇÃO", "SITUATION") \
    X(S_MR_LAB_WHEN, "QUANDO ESCOLHER", "WHEN TO CHOOSE IT") \
    X(S_MR_LAB_BLOCK, "Bloco %c: %d bytes a partir do byte %d", "Block %c: %d bytes from byte %d") \
    X(S_MR_LAB_BLOCK_WASTE, "Bloco %c: %d bytes a partir do byte %d, com %d de sobra (-)", \
                            "Block %c: %d bytes from byte %d, %d of them waste (-)") \
    X(S_MR_LAB_START, "A região está vazia. Peça alguns blocos.", "The region is empty. Ask for some blocks.") \
    X(S_MR_LAB_GOT_GAP, "Coube no primeiro espaço livre com tamanho suficiente.", "It fit in the first free gap that was large enough.") \
    X(S_MR_LAB_GOT_NEXT, "A arena só andou o seu marcador: %d bytes usados.", "The arena just moved its marker: %d bytes used.") \
    X(S_MR_LAB_GOT_TOP, "Foi para o topo da pilha. Só ele pode voltar agora.", "It went to the top of the stack. Only it can go back now.") \
    X(S_MR_LAB_GOT_SLOT, "Tomou a primeira vaga livre. Cada vaga tem 128 bytes, caiba quanto couber.", \
                         "It took the first free slot. Each slot has 128 bytes, however few are used.") \
    X(S_MR_LAB_GOT_BUDDY, "Arredondado para uma potência de dois, num múltiplo do seu tamanho.", \
                          "Rounded to a power of two, at a multiple of its size.") \
    X(S_MR_LAB_GOT_CLASS, "Foi para uma página da sua classe. Cada página de 256 bytes guarda um só tamanho.", \
                          "It went to a page of its class. Each 256-byte page holds a single size.") \
    X(S_MR_LAB_TOO_LARGE, "Recusado: aqui nenhum bloco passa de %d bytes. Um alocador real teria outro caminho para os grandes.", \
                          "Refused: no block here is larger than %d bytes. A real allocator would have another path for large ones.") \
    X(S_MR_LAB_OTHER_CLASS, "Recusado: há %d bytes livres, mas em páginas de outras classes.", \
                            "Refused: %d bytes are free, but in pages of other classes.") \
    X(S_MR_LAB_NO_ROOM, "Recusado: restam só %d bytes. Em C, malloc devolveria NULL.", "Refused: only %d bytes are left. In C, malloc would return NULL.") \
    X(S_MR_LAB_SPLIT, "Recusado: há %d bytes livres, mas o maior espaço contínuo tem %d. Isto é fragmentação externa.", \
                      "Refused: %d bytes are free, but the largest gap has %d. This is external fragmentation.") \
    X(S_MR_LAB_FREED, "Bloco %c liberado: %d bytes voltaram, no lugar onde estavam.", "Block %c freed: %d bytes came back, where they were.") \
    X(S_MR_LAB_NOTHING, "Não há bloco para liberar.", "There is no block to free.") \
    X(S_MR_LAB_ONLY_ALL, "A arena não devolve um bloco sozinho. R devolve todos de uma vez.", \
                         "An arena does not give back a single block. R gives them all back at once.") \
    X(S_MR_LAB_ONLY_LAST, "A pilha só aceita de volta o último bloco. Escolha-o com as setas.", \
                          "A stack only takes back the last block. Choose it with the arrows.") \
    X(S_MR_LAB_RESET, "Tudo devolvido de uma vez.", "Everything given back at once.") \
    X(S_MR_LAB_WHEN_MALLOC, "Um alocador geral serve quando os blocos têm tamanhos e vidas diferentes: cada um volta na sua hora. O preço é procurar espaço, cuidar de cada free e conviver com buracos.", \
                            "A general allocator fits when blocks have different sizes and lifetimes: each one goes back in its own time. The price is searching for space, minding every free and living with gaps.") \
    X(S_MR_LAB_WHEN_ARENA, "Uma arena serve quando tudo termina junto: um turno, um arquivo lido, um quadro na tela. Pedir é somar um número. O preço é que nada volta antes do fim.", \
                           "An arena fits when everything ends together: a turn, a file read, a frame on the screen. Asking is adding a number. The price is that nothing goes back before the end.") \
    X(S_MR_LAB_WHEN_STACK, "Uma pilha serve a etapas dentro de etapas: carregar uma fase, usar, desfazer. Pedir continua sendo somar, e o último bloco pode voltar. O preço é a ordem: quem chegou por último sai primeiro.", \
                           "A stack suits stages within stages: load a level, use it, undo it. Asking is still adding, and the last block can go back. The price is the order: last in, first out.") \
    X(S_MR_LAB_WHEN_POOL, "Um pool serve a muitos objetos do mesmo tamanho que vão e voltam, como ratos ou balas. Qualquer vaga livre serve, sem busca. O preço é a sobra de quem pede menos, e um tamanho máximo.", \
                          "A pool suits many objects of the same size that come and go, such as rats or bullets. Any free slot will do, with no search. The price is the waste when less is asked for, and a maximum size.") \
    X(S_MR_LAB_WHEN_BUDDY, "Um buddy serve a blocos grandes, em tamanhos próximos de potências de dois. Dividir e juntar são contas rápidas. O preço é a sobra, que pode chegar perto da metade do bloco.", \
                           "A buddy system suits large blocks, in sizes close to powers of two. Splitting and joining are quick sums. The price is the waste, which can come close to half of the block.") \
    X(S_MR_LAB_WHEN_CLASSES, "Classes de tamanho servem a programas com muitos objetos pequenos e variados. É a ideia do jemalloc e do mimalloc. O preço são páginas pela metade, presas à classe até esvaziar.", \
                             "Size classes suit programs with many small, varied objects. It is the idea of jemalloc and mimalloc. The price is half-full pages, tied to their class until they empty.") \
    X(S_MR_LAB_HELP, "1 +64  2 +128  3 +256  4 +100  F libera o primeiro  ←→ bloco  Del libera  Tab troca  R zera  ESC", \
                     "1 +64  2 +128  3 +256  4 +100  F frees the first  ←→ block  Del frees  Tab switches  R resets  ESC") \
    /* --- the terminal --- */ \
    X(S_HELP_MEMORIES, "  memorias Rat Memories: malloc, free e arenas, à parte", \
                       "  memories Rat Memories: malloc, free and arenas, apart")

#endif
