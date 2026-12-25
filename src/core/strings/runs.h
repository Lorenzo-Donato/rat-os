#ifndef RATOS_STRINGS_RUNS_H
#define RATOS_STRINGS_RUNS_H

/* The strings of runs: modules, tasks, cards and rounds. Included by core/i18n.h only. */
#define RATOS_STRINGS_RUNS(X) \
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
    X(S_TK_PAIR, "Dupla", "Pair") \
    X(S_TK_WATCH, "Vigília", "Watch") \
    X(S_TK_MODULE, "Prova do módulo", "Module test") \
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
    X(S_TK_PAIR_RULE, "Só duas marcas têm números que somam %d. Aperte as duas no mesmo turno, e nenhuma outra.", "Only two marks have numbers that add up to %d. Press both in the same turn, and no other.") \
    X(S_TK_WATCH_RULE, "Há %d marcas. Mantenha um rato em cima de cada uma por %d turnos seguidos. Não precisa apertar.", "There are %d marks. Keep a rat on each of them for %d turns in a row. No need to press.") \
    X(S_TK_MODULE_RULE, "Use o último módulo que você pegou em %d turnos, e só quando o resto de turn() por %d é %d. tarefa.c diz o que conta como usar.", "Use the last module you took in %d turns, and only when turn() divided by %d leaves %d. tarefa.c says what counts as using it.") \
    X(S_TK_RISK, "Apertar errado apaga as marcas acesas e fere o rato.", "A wrong press puts the marks out and hurts the rat.") \
    X(S_TK_RISK_VAULT, "Apertar com uma marca vazia fere quem apertou.", "Pressing while a mark is empty hurts whoever pressed.") \
    X(S_TK_RISK_SUPPLY, "Soltar outro material fere o rato.", "Leaving another material hurts the rat.") \
    X(S_TK_RISK_RAIN, "Cada telha tira um ponto de vida.", "Each tile takes a point of health.") \
    X(S_TK_RISK_WATCH, "Se um rato sai, a marca dele volta a contar do zero.", "If a rat leaves, its mark counts from zero again.") \
    X(S_TK_RISK_MODULE, "Usar o módulo em outro turno zera a conta.", "Using the module in another turn takes the count to zero.") \
    X(S_TK_HEAD, "Rodada %d: %s.", "Round %d: %s.") \
    X(S_TK_WORDS, "Você tem marks(), mark_x(i), mark_y(i), mark_value(i), mark_done(i), press(), stay(), e claim(i) e on_mark(i) em lib.c.", "You have marks(), mark_x(i), mark_y(i), mark_value(i), mark_done(i), press(), stay(), and claim(i) and on_mark(i) in lib.c.") \
    X(S_TK_WORDS_VAULT, "Você tem marks(), mark_x(i), mark_y(i), mark_taken(i), press(), stay(), e claim(i) e on_mark(i) em lib.c.", "You have marks(), mark_x(i), mark_y(i), mark_taken(i), press(), stay(), and claim(i) and on_mark(i) in lib.c.") \
    X(S_TK_WORDS_RAIN, "Você tem turn(), my_x(), my_y(), move(d), stay(), e can_step(d), dx(d) e dy(d) em lib.c.", "You have turn(), my_x(), my_y(), move(d), stay(), and can_step(d), dx(d) and dy(d) in lib.c.") \
    X(S_TK_WORDS_WATCH, "Você tem marks(), mark_x(i), mark_y(i), mark_done(i), stay(), e claim(i), on_mark(i) e enemy_beside() em lib.c.", "You have marks(), mark_x(i), mark_y(i), mark_done(i), stay(), and claim(i), on_mark(i) and enemy_beside() in lib.c.") \
    X(S_TK_WORDS_MODULE, "Você tem turn(), task_open(), stay(), as palavras do módulo, claim(i) em lib.c e put_up(kind, many) em obras.c.", "You have turn(), task_open(), stay(), the words of the module, claim(i) in lib.c and put_up(kind, many) in obras.c.") \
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
    X(S_RN_NOT_TOLD_SUM, "Nenhuma função conta a regra ao programa: mark_value(i) dá os números, e achar a dupla é com você.", \
      "No function tells the program the rule: mark_value(i) gives the numbers, and finding the pair is up to you.") \
    X(S_RN_NOT_TOLD_WATCH, "mark_done(i) conta há quantos turnos seguidos há um rato na marca i.", \
      "mark_done(i) counts for how many turns in a row there has been a rat on mark i.") \
    X(S_RN_NOT_TOLD_MODULE, "O arquivo do módulo também roda todo turno. Se ele usar o módulo fora de hora, a conta volta a zero: olhe os dois.", \
      "The module's file runs every turn too. If it uses the module at the wrong time, the count goes back to zero: look at both.") \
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
    X(S_RN_WRITE, "A regra está à esquerda; onde há TODO, falta código. Ctrl+E ensaia, Ctrl+P roda, F7 anda um turno.", \
      "The rule is on the left; a TODO is code to write. Ctrl+E rehearses, Ctrl+P runs, F7 steps.") \
    X(S_RN_WRITE_BOTH, "%s também está aberto, com as palavras novas: Ctrl+Tab. Ctrl+E ensaia, Ctrl+P roda.", \
      "%s is open too, with the new words: Ctrl+Tab. Ctrl+E rehearses, Ctrl+P runs.") \
    X(S_RN_WRITE_BOTH_AGAIN, "%s voltou como você deixou na última vez: Ctrl+Tab. Ctrl+E ensaia, Ctrl+P roda.", \
      "%s is back as you left it last time: Ctrl+Tab. Ctrl+E rehearses, Ctrl+P runs.") \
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
    X(S_RN_FILE_OPEN, "TODO em %s, linha %d%s%s", \
      "TODO in %s, line %d%s%s") \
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
    X(S_AU_NOTE, "Escreva uma vez, compile (F5), rode (Ctrl+P) e assista: do primeiro ao último turno o programa não muda. Ele tem de reagir sozinho ao que o jogo avisa, com as funções on_ e com event().", \
      "Write once, build (F5), run (Ctrl+P) and watch: from the first turn to the last the program does not change. It has to react by itself to what the game tells, with the on_ functions and event().") \
    X(S_AU_RECORD, "Autônomas: %d até o fim, %d vencida(s).", "Autonomous: %d to the end, %d won.") \
    X(S_AU_STARTED, "R-07: contra %s, no primeiro turno o programa é lacrado. Espaço no F1 ou Ctrl+P roda.", \
      "R-07: against %s, at the first turn the program is sealed. Space in F1 or Ctrl+P runs.") \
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
    X(S_BT_LEAGUE_FREE, "A liga e as versões são do modo livre: mude a Partida.", \
      "The league and the versions belong to free mode: change the Match.") \
    X(S_BT_HELP_RUN, "↑ ↓ escolhem  ← → mudam  Enter começa  C bancada  ESC volta", \
      "↑ ↓ choose  ← → change  Enter starts  C bench  ESC goes back") \
    X(S_RN_HELP_OPS, "Espaço joga  F7 turno  E ensaia  M modo  L legenda  +/- ritmo  Z zoom  F10 mapa  Tab rato  H rever", \
      "Space plays  F7 turn  E rehearses  M mode  L legend  +/- speed  Z zoom  F10 map  Tab rat  H replay") \
    X(S_RN_HELP_CODE, "Ctrl+P roda  Ctrl+E ensaia  F7 turno  Ctrl+Tab aba  F6 erro  F10 foco  F4 palavras  F1 mapa", "Ctrl+P runs  Ctrl+E rehearses  F7 turn  Ctrl+Tab tab  F6 error  F10 focus  F4 words  F1 map") \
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
    X(S_RP_TIP_CLOSING, "Nos 20 turnos finais do 12 × 12 bastam 4 setores, se a rival tiver menos, por 6 turnos seguidos.", "In the last 20 turns of a 12 × 12, 4 sectors are enough if the rival has fewer, for 6 turns in a row.") \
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
                        "(%d,%d) is a deposit or the nest: you cannot walk onto it")

#endif
