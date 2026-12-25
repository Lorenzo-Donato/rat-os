#ifndef RATOS_STRINGS_MONITOR_H
#define RATOS_STRINGS_MONITOR_H

/* The strings of the monitor: waste, economy and what the rats did. Included by core/i18n.h only. */
#define RATOS_STRINGS_MONITOR(X) \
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
    X(S_AR_PAUSED_BY, "Parou no turno %d: %s. Ctrl+P continua; 1 a 6 no F1 escolhem o que para.", \
                      "Stopped at turn %d: %s. Ctrl+P goes on; 1 to 6 in F1 pick the reasons.") \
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
    X(S_AR_NO_ERROR, "A última build não tem erro para mostrar.", "The last build has no error to show.")

#endif
