#ifndef RATOS_STRINGS_MENTOR_H
#define RATOS_STRINGS_MENTOR_H

/* What R-07 says beside any activity: tasks, hints, reasons, diagnosis. */
#define RATOS_STRINGS_MENTOR(X) \
    X(S_MN_TITLE, "R-07 EXPLICA", "R-07 EXPLAINS") \
    X(S_MN_TAB_TASKS, "Tarefas", "Tasks") \
    X(S_MN_TAB_HINT, "Dica", "Hint") \
    X(S_MN_TAB_WHY, "Por quê?", "Why?") \
    X(S_MN_TAB_FOUND, "O que aconteceu", "What happened") \
    X(S_MN_HELP, "Tab muda de página  F9 manual  Ctrl+O praticar no RatStudio  F12/Esc volta ao jogo", \
                 "Tab changes page  F9 handbook  Ctrl+O practice in RatStudio  F12/Esc back to the game") \
    X(S_MN_HELP_HINT, "D mais ajuda  A dica anterior  Tab página  F9 manual  Ctrl+O praticar  Esc volta", \
                      "D more help  A previous hint  Tab page  F9 handbook  Ctrl+O practice  Esc back") \
    X(S_MN_HELP_WHY, "↑↓ escolhe a pergunta  PgUp/PgDn lê  Tab página  F9 manual  Esc volta", \
                     "↑↓ choose a question  PgUp/PgDn read  Tab page  F9 handbook  Esc back") \
    X(S_MN_RETURN, "Prática. Esc volta para onde você estava, com tudo como ficou.", \
                   "Practice. Esc goes back to where you were, with everything as you left it.") \
    X(S_MN_KEY, "F9 manual  F12 R-07", "F9 help  F12 R-07") \
    X(S_MN_ASK, "F12: R-07 mostra tarefas, dicas e o porquê.", "F12: R-07 shows tasks, hints and the reasons.") \
    X(S_MN_NO_HINT, "Nenhuma dica ainda", "No hint yet") \
    X(S_MN_CONCEPT, "Conceito", "Concept") \
    X(S_MN_STRATEGY, "Estratégia", "Strategy") \
    X(S_MN_STRUCTURE, "Estrutura de dados", "Data structure") \
    X(S_MN_PSEUDOCODE, "Pseudocódigo", "Pseudocode") \
    X(S_MN_PARTIAL, "Parte do código", "Part of the code") \
    X(S_MN_HINT_START, "São cinco dicas, da ideia até uma parte do código. Aperte D para abrir a primeira. Cada uma só aparece se você pedir, e nenhuma escreve no seu arquivo. Se já sabe como fazer, ignore: nada aqui é cobrado.", \
                       "There are five hints, from the idea to a part of the code. Press D to open the first. Each one shows only if you ask, and none writes to your file. If you already know how, ignore this: nothing here is required.") \
    X(S_MN_HINT_MORE, "D abre a próxima: %s.", "D opens the next: %s.") \
    X(S_MN_HINT_END, "Esta é a última. A ideia pode ter outras formas: se o seu jeito cumpre o objetivo, ele está certo.", \
                     "This is the last one. The idea may take other forms: if your way meets the goal, it is right.") \
    X(S_MN_HINT_LEVEL, "O nível %s para aqui. Para ver todas, mude a dificuldade nas opções.", \
                       "The %s level stops here. To see them all, change the difficulty in the options.") \
    X(S_MN_HINT_NONE, "Não há dica para esta tela.", "There is no hint for this screen.") \
    X(S_MN_HINT_ROUND, "Rodada %d: %s", "Round %d: %s") \
    X(S_MN_WHY_LIST, "PERGUNTAS", "QUESTIONS") \
    X(S_MN_WHY_LINE, "No seu código, linha %d:", "In your code, line %d:") \
    X(S_MN_WHY_NONE, "Nenhuma pergunta aqui ainda. Escreva um pouco de código e volte.", \
                     "No question here yet. Write some code and come back.") \
    X(S_MN_REQUIRED, "Obrigatório para vencer", "Required to win") \
    X(S_MN_ADVISED, "Sugestões, se quiser", "Suggestions, if you like") \
    X(S_MN_OPTIONAL, "Desafios opcionais", "Optional challenges") \
    X(S_MN_NEXT, "Falta: %s", "To do: %s") \
    X(S_MN_NOTHING, "Tudo o que é obrigatório está feito.", "All that is required is done.") \
    X(S_MN_KEEPS, "R-07 nunca muda o seu código. Estas tarefas acompanham a partida.", \
                  "R-07 never changes your code. These tasks follow the match.") \
    X(S_MN_PAGE_IS, "Manual sobre isto: %s (F9)", "Handbook on this: %s (F9)") \
    X(S_MN_PRACTICE_IS, "Treino isolado: %s (Ctrl+O)", "Practice by itself: %s (Ctrl+O)") \
    X(S_MN_T_STORE, "Guarde %d bytes no ninho. Agora: %d.", "Store %d bytes in the nest. Now: %d.") \
    X(S_MN_T_REACH, "Leve um rato até a marca ><, em até %d turnos.", "Take a rat to the mark ><, within %d turns.") \
    X(S_MN_T_DEFEAT, "Derrube %d insetos. Agora: %d.", "Beat %d bugs. Now: %d.") \
    X(S_MN_T_STAGES, "%s Etapas: %d de %d.", "%s Stages: %d of %d.") \
    X(S_MN_T_TIME, "Faça isso até o turno %d. Agora é o %d.", "Do it by turn %d. It is now turn %d.") \
    X(S_MN_T_STEP, "Faça um rato sair do lugar.", "Get a rat to move.") \
    X(S_MN_T_GATHER, "Colha o primeiro byte: gather, ao lado da comida.", "Gather the first byte: gather, beside the food.") \
    X(S_MN_T_DELIVER, "Faça a primeira entrega: drop, ao lado do ninho.", "Make the first delivery: drop, beside the nest.") \
    X(S_MN_T_BITE, "Acerte a primeira mordida.", "Land the first bite.") \
    X(S_MN_T_CLEAN, "Vença sem perder nenhum turno contra parede, ninho ou outro rato.", \
                    "Win without losing a turn against a wall, the nest or another rat.") \
    X(S_MN_T_FAST, "Vença em até %d turnos.", "Win within %d turns.") \
    X(S_MN_T_ALIVE, "Vença sem perder nenhum rato.", "Win without losing a rat.") \
    X(S_MN_T_BFS, "Chegue por uma busca em largura, que sirva a qualquer mapa.", "Get there by a breadth-first search that works on any map.") \
    X(S_MN_T_BATTLE, "Termine na frente ou derrube o ninho rival. Pontos: %d a %d.", "End ahead or bring the rival nest down. Points: %d to %d.") \
    X(S_MN_T_NEST, "Mantenha o seu ninho de pé: %d de %d.", "Keep your nest standing: %d of %d.") \
    X(S_MN_T_RUN_TASK, "Resolva a tarefa da rodada, que vale um selo. %s", "Solve the round's task, worth a seal. %s") \
    X(S_MN_T_SEALS, "Junte selos: cada um vale %d pontos no fim. Agora: %d.", "Collect seals: each is worth %d points in the end. Now: %d.") \
    X(S_MN_T_DRILL, "Acerte as %d situações, do jeito que preferir.", "Get the %d situations right, in any way you like.") \
    X(S_MN_T_DRILL_WORDS, "Use o que o exercício treina: %s.", "Use what the exercise trains: %s.") \
    X(S_MN_T_DRILL_LOOK, "Olhe pelo menos duas situações no quadro antes de escrever (PgDn).", "Look at two situations on the board, at least, before writing (PgDn).") \
    X(S_MN_F_DRILL, "Parou na situação %d de %d.", "It stopped at situation %d of %d.") \
    X(S_MN_F_DRILL_HOW, "O quadro ao lado mostra essa situação. Faça a conta dela no papel e siga o seu código linha a linha.", "The board beside shows that situation. Work it out on paper and follow your code line by line.") \
    X(S_MN_F_DRILL_OK, "As %d situações deram certo.", "The %d situations came out right.") \
    X(S_MN_D_STRATEGY, "Escolha uma situação no quadro e diga em voz alta o que o rato deve fazer nela. Depois ache a chamada que dá o fato que você usou para decidir. Só então escreva.", "Pick a situation on the board and say aloud what the rat should do in it. Then find the call that gives the fact you used to decide. Only then write.") \
    X(S_MN_D_STRUCTURE, "Uma variável para cada resposta que o programa vai usar mais de uma vez, com um nome que diga o que ela guarda.", "One variable for each answer the program uses more than once, with a name that says what it holds.") \
    X(S_MN_D_BOARD, "O juiz lê o resultado no quadro da colônia, nas primeiras %d posições.", "The judge reads the result on the colony's board, in the first %d places.") \
    X(S_MN_D_MEMORY, "O juiz lê o resultado na memória do rato, nas primeiras %d posições.", "The judge reads the result in the rat's memory, in the first %d places.") \
    X(S_MN_D_PARTIAL, "// as chamadas que o exercício treina:", "// the calls the exercise trains:") \
    X(S_MN_LOST, "Procure a página Por quê? quando uma conta parecer mágica.", "Look at the Why? page when a sum looks like magic.") \
    X(S_MN_DONE, "O obrigatório está feito! Agora só sobra desafio opcional.", "The required part is done! Only optional challenges are left.") \
    X(S_MN_SAYS_HINT, "Peça só a ajuda de que precisa. Eu espero.", "Ask only for the help you need. I will wait.") \
    X(S_MN_SAYS_WHY, "Nada aqui é mágica. Escolha uma pergunta e eu faço a conta com você.", "Nothing here is magic. Choose a question and I will work it out with you.") \
    X(S_MN_SAYS_FOUND, "Só conto o que vi acontecer. Quando for palpite, eu aviso.", "I only tell what I saw happen. When it is a guess, I say so.") \
    X(S_MN_SAYS_FREE, "Abra uma atividade e eu acompanho você. Enquanto isso, pergunte o que quiser.", "Open an activity and I will go along. Meanwhile, ask what you like.") \
    X(S_MN_SUBJECTS, "Setas dos lados mudam o assunto: %s", "Side arrows change the subject: %s") \
    X(S_MN_NO_TASKS, "Nenhuma atividade aberta nesta tela.", "No activity is open on this screen.") \
    X(S_MN_T_ROUND, "%s (mais %d turnos): %s", "%s (%d more turns): %s") \
    X(S_MN_T_NEXT_ROUND, "Prepare-se: a próxima rodada será %s.", "Get ready: the next round will be %s.") \
    X(S_MN_T_HIT, "Revise %s:%d: %s não ajuda nesta rodada.", "Review %s:%d: %s does not help in this round.") \
    X(S_MN_T_RECRUIT, "Há lugar e bytes para mais um operário.", "There is room and bytes for one more worker.") \
    X(S_MN_T_DEBT, "A manutenção não foi paga: os ratos pensam menos. Guarde bytes.", "Upkeep was not paid: the rats think less. Save some bytes.") \
    X(S_MN_T_FIX, "Corrija %s:%d: %s (%d vezes).", "Fix %s:%d: %s (%d times).") \
    X(S_MN_T_WAYS, "Outros jeitos de vencer: monumento, conhecimento, economia ou território.", "Other ways to win: monument, knowledge, economy or territory.") \
    X(S_MN_T_REPERTOIRE, "Use mais recursos da colônia. Repertório: %d.", "Use more of what the colony can do. Repertoire: %d.") \
    X(S_MN_T_FIRST, "Acerte a saída do primeiro caso.", "Get the first case output right.") \
    X(S_MN_T_EMPTY, "Acerte a saída para a sequência vazia (n = 0).", "Get the output right for the empty sequence (n = 0).") \
    X(S_MN_T_ARRAY, "Declare um vetor local para guardar os valores.", "Declare a local array to store the values.") \
    X(S_MN_F_OVER, "A saída está certa. Para concluir, reduza o custo até o limite.", "The output is correct. To finish, bring the cost down to the limit.") \
    X(S_MN_F_LOOPS, "Revise o custo dos laços. Qual busca percorre os mesmos dados a cada chamada?", "Review loop complexity. Which search scans the same data on every call?") \
    X(S_MN_F_ALLOC, "Revise a capacidade dos blocos. No F4, procure pedidos repetidos e veja onde pode reutilizar espaço.", "Review block capacity. In F4, look for repeated requests and opportunities to reuse space.") \
    X(S_MN_F_PREDICT, "A previsão não bate com a execução. Confira o que a pergunta mede antes de tentar de novo.", "Your prediction differs from the run. Check what the question measures before trying again.") \
    X(S_MN_F_INSPECT, "A inspeção da memória ainda não chegou ao fim.", "The memory inspection is still incomplete.") \
    X(S_MN_F_PREDICT_OK, "Sua previsão bate com a execução da RatVM.", "Your prediction matches the RatVM run.") \
    X(S_MN_T_OUTPUT, "O resultado precisa estar certo em todos os casos.", "The result must be right in every case.") \
    X(S_MN_T_CONCEPT, "Use o que a missão treina: %s.", "Use what the mission trains: %s.") \
    X(S_MN_T_BRIEF, "Entenda o pedido: diga em voz alta o que entra e o que sai.", "Understand the request: say aloud what goes in and what comes out.") \
    X(S_MN_T_BUILD, "Faça o programa compilar.", "Get the program to compile.") \
    X(S_MN_T_PAR, "Resolva com até %d passos por caso.", "Solve it within %d steps per case.") \
    X(S_MN_T_OTHER, "Resolva de outro jeito. Soluções diferentes até agora: %d.", "Solve it another way. Different solutions so far: %d.") \
    X(S_MN_T_LEAK, "Devolva toda a memória que pediu.", "Give back all the memory you asked for.") \
    X(S_MN_T_PREDICT, "Responda antes de rodar.", "Answer before running.") \
    X(S_MN_T_WALK, "Rode e ande pela memória até o último passo.", "Run it and walk through memory to the last step.") \
    X(S_MN_F_NOTHING, "Nada para analisar ainda. Rode o programa e volte: eu só falo do que aconteceu de verdade.", \
                      "Nothing to analyze yet. Run the program and come back: I only speak of what really happened.") \
    X(S_MN_F_CLEAN, "Não vi nenhum problema até aqui. Se o objetivo ainda não foi cumprido, veja a página Tarefas.", \
                    "I saw no problem so far. If the goal is not met yet, see the Tasks page.") \
    X(S_MN_GOOD, "Deu certo", "It worked") \
    X(S_MN_FACT, "Aconteceu", "It happened") \
    X(S_MN_GUESS, "Talvez (é uma hipótese)", "Maybe (it is a guess)") \
    X(S_MN_WHERE, "Onde: %s", "Where: %s") \
    X(S_MN_EFFECT, "Consequência: %s", "Consequence: %s") \
    X(S_MN_HOW, "Investigue: %s", "Look into it: %s") \
    X(S_MN_LEARN, "Conceito: %s (página Por quê?)", "Concept: %s (Why? page)") \
    X(S_MN_G_WON, "Objetivo cumprido no turno %d.", "Goal met on turn %d.") \
    X(S_MN_G_WON_HOW, "Funcionou porque %d de cada 100 turnos dos ratos deram resultado. Outro programa também pode vencer.", \
                      "It worked because %d out of every 100 rat turns got something done. Another program may win too.") \
    X(S_MN_G_LESS_WASTE, "Você perdeu menos turnos do que na partida anterior: %d contra %d.", "You lost fewer turns than in the match before: %d against %d.") \
    X(S_MN_G_MORE, "Seus ratos pegaram mais bytes do que na partida anterior: %d contra %d.", "Your rats picked up more bytes than in the match before: %d against %d.") \
    X(S_MN_G_NEXT, "Compare as duas versões do código e guarde o que mudou.", "Compare the two versions of the code and keep what changed.") \
    X(S_MN_F_TIME, "O tempo acabou no turno %d, com %d de %d.", "Time ran out on turn %d, with %d of %d.") \
    X(S_MN_F_TIME_EFFECT, "O objetivo não foi cumprido. O resto desta página mostra para onde foram os turnos.", \
                          "The goal was not met. The rest of this page shows where the turns went.") \
    X(S_MN_F_TIME_HOW, "Quantos turnos leva uma viagem? Quantas cabem no tempo?", "How many turns does a trip take? How many fit in the time?") \
    X(S_MN_F_EATEN, "Os ratos morreram antes do fim.", "The rats died before the end.") \
    X(S_MN_F_FAULT, "O programa quebrou %d vezes.", "The program broke %d times.") \
    X(S_MN_F_FAULT_EFFECT, "O rato que quebra perde o turno, e em batalha a colônia ainda paga.", "The rat that breaks loses the turn, and in battle the colony pays too.") \
    X(S_MN_F_FAULT_HOW, "Abra a linha em F2 e veja o valor das variáveis no instante da falha.", "Open the line in F2 and see the values of the variables when it failed.") \
    X(S_MN_F_SITE, "%s: %d vezes, por %d ratos. A última foi no turno %d.", "%s: %d times, by %d rats. The last was on turn %d.") \
    X(S_MN_F_SITE_ONE, "%s: %d vezes. A última foi no turno %d.", "%s: %d times. The last was on turn %d.") \
    X(S_MN_F_SITE_EFFECT, "Cada vez é um turno perdido: nesta partida, foram %d de %d.", "Each time is a lost turn: in this match, %d of %d.") \
    X(S_MN_F_OUTSIDE, "fora do seu código", "outside your code") \
    X(S_MN_F_VALUES, "%s:%d  %s", "%s:%d  %s") \
    X(S_MN_F_BACK, "Um rato andou e voltou para a casa de onde saiu: %d vezes.", "A rat walked and went back to the cell it came from: %d times.") \
    X(S_MN_F_BACK_EFFECT, "São dois turnos gastos para ficar no mesmo lugar.", "It is two turns spent to stay in the same place.") \
    X(S_MN_F_BACK_GUESS, "Duas regras podem estar se desfazendo: uma manda ir, e a outra manda voltar.", "Two rules may be undoing each other: one says go, and the other says come back.") \
    X(S_MN_F_BACK_HOW, "Siga esse rato com F7 e anote qual if decide em cada turno.", "Follow that rat with F7 and note which if decides on each turn.") \
    X(S_MN_F_NO_GATHER, "Em %d turnos, nenhum rato colheu nada.", "In %d turns, no rat gathered anything.") \
    X(S_MN_F_NO_GATHER_EFFECT, "Sem colheita não há o que entregar.", "With nothing gathered, there is nothing to deliver.") \
    X(S_MN_F_NO_GATHER_HOW, "O rato chega ao lado da comida? Se chega, para que lado ele chama gather?", "Does the rat get beside the food? If so, which way does it call gather?") \
    X(S_MN_F_NO_DROP, "Os ratos colheram %d bytes e entregaram %d.", "The rats gathered %d bytes and delivered %d.") \
    X(S_MN_F_NO_DROP_EFFECT, "Comida na bochecha não conta: só a que chega ao ninho.", "Food in the cheeks does not count: only what reaches the nest.") \
    X(S_MN_F_NO_DROP_HOW, "O que o seu programa manda fazer quando my_cargo() chega a cargo_max()?", "What does your program order when my_cargo() reaches cargo_max()?") \
    X(S_MN_F_IDLE_RAT, "O rato %d passou %d de %d turnos sem andar, colher, trabalhar nem lutar.", "Rat %d spent %d of %d turns without walking, gathering, working or fighting.") \
    X(S_MN_F_IDLE_EFFECT, "Ele come como os outros e não produz.", "It eats like the others and produces nothing.") \
    X(S_MN_F_IDLE_HOW, "Selecione esse rato com Tab em F1 e veja no F2 a última linha que rodou.", "Select that rat with Tab in F1 and see in F2 the last line that ran.") \
    X(S_MN_F_STOCK, "Em %d turnos havia %d bytes ou mais parados no ninho, e lugar para mais ratos.", "For %d turns there were %d bytes or more idle in the nest, and room for more rats.") \
    X(S_MN_F_STOCK_EFFECT, "Byte parado não rende. Um operário a mais faria viagens nesse tempo.", "Idle bytes yield nothing. One more worker would have made trips in that time.") \
    X(S_MN_F_STOCK_HOW, "Seu on_colony_turn chama recruit? Em que condição?", "Does your on_colony_turn call recruit? Under what condition?") \
    X(S_MN_F_LOST, "Você perdeu %d ratos e derrubou %d.", "You lost %d rats and beat %d.") \
    X(S_MN_F_LOST_EFFECT, "Cada rato perdido leva junto a carga e o preço dele.", "Each rat lost takes its load and its price along.") \
    X(S_MN_F_LOST_HOW, "Antes de andar, o rato olha se há um inimigo ao lado?", "Before walking, does the rat check whether an enemy is beside it?") \
    X(S_MN_F_WALLS, "Depois do desabamento, os ratos bateram em parede %d vezes.", "After the cave-in, the rats ran into walls %d times.") \
    X(S_MN_F_WALLS_EFFECT, "O caminho antigo pode estar fechado.", "The old way may be closed.") \
    X(S_MN_F_WALLS_HOW, "Olhe a casa da frente antes de andar e tente outro lado se for parede.", "Look at the next cell before walking and try another side if it is a wall.") \
    X(S_MN_F_THINK, "O programa gastou o limite de passos: %d vezes.", "The program ran out of steps: %d times.") \
    X(S_MN_F_THINK_EFFECT, "O rato para de pensar no meio e perde o turno.", "The rat stops thinking midway and loses the turn.") \
    X(S_MN_F_THINK_HOW, "Há um laço que percorre o mapa inteiro a cada turno? Dá para guardar a resposta?", "Is there a loop that goes through the whole map every turn? Can the answer be kept?") \
    X(S_MN_F_RIVAL, "A rival passou à frente no turno %d.", "The rival took the lead on turn %d.") \
    X(S_MN_F_RIVAL_HOW, "Volte a esse turno com H e compare o que cada colônia fazia.", "Go back to that turn with H and compare what each colony was doing.") \
    X(S_MN_F_PASSED, "Todos os casos passaram: %d de %d.", "Every case passed: %d of %d.") \
    X(S_MN_F_STEPS, "Gastou %d passos por caso. A meta opcional é %d.", "It took %d steps per case. The optional target is %d.") \
    X(S_MN_F_CORRECT, "A resposta está certa. Rapidez é outra conversa, e é opcional.", "The answer is right. Speed is another matter, and it is optional.") \
    X(S_MN_F_CASE, "Parou no caso %d de %d. Os anteriores passaram.", "It stopped at case %d of %d. The ones before passed.") \
    X(S_MN_F_FIRST_CASE, "Parou no primeiro caso.", "It stopped at the first case.") \
    X(S_MN_F_LINE, "linha %d", "line %d") \
    X(S_MN_F_TRIES, "Foram %d tentativas diferentes sem passar. Refazer a conta de um caso pequeno no papel costuma ajudar.", \
                    "There were %d different attempts without passing. Working a small case on paper usually helps.") \
    X(S_MN_NEEDS, "Isto usa ideias que você ainda não praticou aqui: %s. Se travar, comece por elas.", "This uses ideas you have not practiced here yet: %s. If you get stuck, start with them.") \
    X(S_MN_TIER_INTRO, "introdução", "introduction") \
    X(S_MN_TIER_GUIDED, "prática guiada", "guided practice") \
    X(S_MN_TIER_ALONE, "aplicação independente", "on your own") \
    X(S_MN_TIER_TUNING, "otimização", "optimization") \
    X(S_MN_TIER_MASTERY, "domínio avançado", "advanced mastery") \
    X(S_MN_IDEA, "Ideia: %s", "Idea: %s") \
    X(S_MN_SUMMARY, "Fim: F12 mostra o que deu certo, onde foram os turnos e o próximo passo.", \
                    "The end: F12 shows what worked, where the turns went and the next step.")

#endif
