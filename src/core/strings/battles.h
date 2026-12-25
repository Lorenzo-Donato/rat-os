#ifndef RATOS_STRINGS_BATTLES_H
#define RATOS_STRINGS_BATTLES_H

/* The strings of battles: the setup, the board and the reports. Included by core/i18n.h only. */
#define RATOS_STRINGS_BATTLES(X) \
    X(S_AR_BUDGET, "%s ocupa 1/1 ação. Linha %d ignorada. Use return ou else.", \
                   "%s uses 1/1 action. Line %d skipped. Use return or else.") \
    X(S_AR_NO_DIR, "-1 indica direção ausente. Confira o retorno e teste d >= 0.", \
                   "-1 means no direction. Check the return value and test d >= 0.") \
    X(S_AR_TRAFFIC, "Passagem bloqueada. F3 mostra quem ficou no caminho. Tente outro alvo ou espere.", \
                     "Path blocked. F3 shows who got in the way. Try another target or wait.") \
    X(S_AR_MISSED, "Tempo esgotado (%d/%d). D alterna a dica. F2 edita e F7 testa um turno.", \
                   "Time up (%d/%d). D toggles the hint. F2 edits and F7 tests one turn.") \
    X(S_AR_CONFIRM_FILE, "Restaurar só %s e guardar a versão atual? S confirma, Esc cancela", "Restore only %s and keep a backup? Y confirms, Esc cancels") \
    X(S_AR_BEFORE_FILE, "Antes de restaurar %s", "Before restoring %s") \
    X(S_AR_FILE_RESTORED, "%s restaurado. F5 compila. Para recuperar, use restore %d no terminal.", "%s restored. F5 builds. To recover, use restore %d in the terminal.") \
    X(S_AR_FILE_UNCHANGED, "%s já está no estado inicial.", "%s already matches the starter.") \
    X(S_AR_FILE_YOURS, "%s é seu: não veio com o projeto e não tem versão inicial.", "%s is yours: it did not come with the project and has no first version.") \
    X(S_AR_BEFORE_RESET, "Antes de restaurar a missão", "Before mission reset") \
    X(S_AR_RESET_FAIL, "Falha ao salvar. Missão mantida.", "Save failed. Mission kept.") \
    X(S_AR_RESET_DONE, "Código inicial restaurado. F2 abre bot.c.", "Starter restored. F2 opens bot.c.") \
    X(S_AR_RESET_VERSION, "Missão restaurada. Para recuperar seu projeto, digite restore %d no terminal.", \
                          "Mission reset. To recover your project, type restore %d in the terminal.") \
    X(S_AR_HELP_OPS, "Espaço turno  M modo  L legenda  E ensaio  D dica  R restaura  Shift+R repete  C trilha  F8 seguir", \
                     "Space turn  M mode  L legend  E rehearse  D hint  R reset code  Shift+R retry  C trail  F8 next") \
    X(S_AR_HELP_HAND, "Setas agem  Espaço espera  R recomeça  Tab rato  E termina o ensaio  F2 programa", \
                      "Arrows act  Space waits  R starts over  Tab rat  E ends the rehearsal  F2 program") \
    X(S_AR_HELP_TREE, "Enter abrir  N arquivo  D pasta  R renomear/mover  Del apagar  Ctrl+T editor  ESC sair", \
                      "Enter open  N file  D folder  R rename/move  Del delete  Ctrl+T editor  ESC leave") \
    X(S_AR_NO_WORD, "Sem resultados. Tente move, torre ou carga.", "No matches. Try move, tower or cargo.") \
    X(S_AR_HELP_DOCS, "Digite para buscar na API  ↑↓ página ou palavra  PgUp/PgDn rolar  ESC limpar ou sair", "Type to search the API  ↑↓ page or word  PgUp/PgDn scroll  ESC clear or leave") \
    X(S_AR_WIN_GOAL, "OBJETIVO · etapa %d/%d", "GOAL · stage %d/%d") \
    X(S_AR_HINT, "Dica: %s", "Hint: %s") \
    X(S_AR_API_USED, "Funções deste exercício:", "Functions of this exercise:") \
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
    X(S_AR_LESSON_BUILD, "Build %d pronta, partida do começo. Ctrl+P roda, F7 anda um turno.", "Build %d ready, match from the start. Ctrl+P runs, F7 plays a turn.") \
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
    X(S_BR_TITLE, "BANCADA DA RUN · contra %s · mapa de %d", "RUN BENCH · against %s · %d-cell map") \
    X(S_BR_NONE, "Termine uma run primeiro: a bancada repete a última em outros mapas.", \
      "Finish a run first: the bench repeats the last one on other maps.") \
    X(S_BR_ONLY_ONE, "Não há outra run do mesmo tamanho para comparar: fica só o código da rodada 1.", \
      "There is no earlier run of the same size to compare with: the code of round 1 stays.") \
    X(S_BR_ONCE, "código da rodada 1", "round 1 code only") \
    X(S_BR_BEFORE, "run anterior", "the run before") \
    X(S_BR_MAPS_HEAD, "    seed  última   outro     diferença", "    seed    last   other    difference") \
    X(S_BR_NOW, "última", "last") \
    X(S_BR_SAME, "Dão o mesmo placar nos %d mapas: o que mudou no código nunca entra em jogo.", \
      "They give the same score on all %d maps: what changed in the code never comes into play.") \
    X(S_BR_BETTER, "A última run é melhor aqui: foi mais longe em %d de %d mapas. Por sorte, isso sairia em até %d de cada 100 comparações.", \
      "The last run is better here: it went further on %d of %d maps. By luck, that would come up in at most %d of 100 comparisons.") \
    X(S_BR_UNSURE, "Não dá para dizer: a última foi mais longe em %d de %d mapas, e a sorte sozinha faz isso em até %d de 100 comparações. + joga mais mapas.", \
      "Too close to tell: the last run went further on %d of %d maps, and luck alone does that in up to %d of 100 comparisons. + plays more maps.") \
    X(S_BR_HELP, "← → comparar com  + - mapas  ↑ ↓ mapa  E ecologia  C ou ESC volta", "← → compare with  + - maps  ↑ ↓ map  E ecology  C or ESC goes back") \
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
    X(S_BT_STARTED, "R-07: %s está do outro lado. F2 abre o programa; Espaço no F1 ou Ctrl+P roda.", "R-07: %s is across the map. F2 opens the program; Space in F1 or Ctrl+P runs.") \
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
    X(S_BT_HELP_OPS, "Espaço joga  M modo  +/- ritmo  L legenda  Z zoom  F10 mapa  V visão  Tab rato  H rever  B batalha", \
                     "Space turn  M mode  +/- pace  L legend  Z zoom  F10 map  V view  Tab rat  H replay  B battle") \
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
    X(S_AR_WIN_CONTROL, "CONTROLE · +/- muda o ritmo", "CONTROL · +/- sets the pace") \
    X(S_AR_WIN_COLONY, "COLÔNIA · ratos de pé: %d", "COLONY · rats standing: %d") \
    X(S_AR_WIN_EVENTS, "ACONTECIMENTOS", "EVENTS") \
    X(S_AR_MODE_MANUAL, "manual: Espaço resolve um turno", "manual: Space resolves one turn") \
    X(S_AR_MODE_SEMI, "semiauto: para em", "semi-auto: stops at") \
    X(S_AR_MODE_SEMI_ROUNDS, "semiauto: rodada e", "semi-auto: round and") \
    X(S_AR_MODE_AUTO, "autônomo: vai até o fim da partida", "autonomous: runs to the end of the match") \
    X(S_AR_MODE_AUTO_WAITS, "autônomo, em espera: Espaço ou Ctrl+P roda", "autonomous, waiting: Space or Ctrl+P runs") \
    X(S_AR_KEYS_RUN, " ▶ Ctrl+P roda · F7 um turno ", " ▶ Ctrl+P runs · F7 one turn ") \
    X(S_AR_KEYS_RUN_SEMI, " ▶ Ctrl+P roda até parar · F7 um turno ", " ▶ Ctrl+P runs to the next stop · F7 one turn ") \
    X(S_AR_KEYS_PAUSE, " ■ Ctrl+P pausa · F7 um turno ", " ■ Ctrl+P pauses · F7 one turn ") \
    X(S_AR_KEYS_AGAIN, " ▶ Ctrl+P joga de novo ", " ▶ Ctrl+P plays again ") \
    X(S_AR_RUNS_ALONE, "▶ AUTÔNOMO · %d turno(s)/s", "▶ AUTONOMOUS · %d turn(s)/s") \
    X(S_AR_RUNNING, "▶ RODANDO · %d turno(s)/s", "▶ RUNNING · %d turn(s)/s") \
    X(S_AR_STEPPING, "PASSO A PASSO · %d turno(s)/s", "STEP BY STEP · %d turn(s)/s") \
    X(S_AR_PAUSED, "PAUSADO · %d turno(s)/s", "PAUSED · %d turn(s)/s") \
    X(S_AR_PAUSED_AT, "Pausado no turno %d. Espaço no F1 ou Ctrl+P continua; F7 anda um turno só.", \
                      "Paused at turn %d. Space in F1 or Ctrl+P goes on; F7 plays a single turn.") \
    X(S_AR_GOES_ALONE, "Autônomo: os turnos seguem sozinhos. Ctrl+P pausa, F7 anda um só, + e - no F1 mudam o ritmo.", \
                       "Autonomous: turns go on alone. Ctrl+P pauses, F7 plays just one, + and - in F1 change the pace.") \
    X(S_AR_GOES_SEMI, "Semiauto: roda até um motivo de parada do F1. Ctrl+P pausa antes; M no F1 muda para autônomo.", \
                      "Semi-auto: runs to a reason to stop set in F1. Ctrl+P pauses sooner; M in F1 goes autonomous.") \
    X(S_SY_TITLE, "LEGENDA · L ou ESC fecha", "LEGEND · L or ESC closes") \
    X(S_SY_MAP, "MAPA", "MAP") \
    X(S_SY_FOG, "nunca visto (névoa)", "never seen (fog)") \
    X(S_SY_FLOOR, "chão à vista", "floor in sight") \
    X(S_SY_FLOOR_FAR, "chão fora de vista", "floor out of sight") \
    X(S_SY_WALL, "parede", "wall") \
    X(S_SY_TARGET, "destino da missão", "the mission's target") \
    X(S_SY_NEST, "seu ninho", "your nest") \
    X(S_SY_RIVAL_NEST, "ninho rival", "rival nest") \
    X(S_SY_BYTES, "bytes (migalhas)", "bytes (crumbs)") \
    X(S_SY_WOOD, "madeira", "wood") \
    X(S_SY_SCRAP, "sucata", "scrap") \
    X(S_SY_STONE, "pedra (só na carga)", "stone (only as cargo)") \
    X(S_SY_CORRUPT, "célula corrompida", "corrupted cell") \
    X(S_SY_FIND, "item; número: qualidade", "item; number: quality") \
    X(S_SY_TURN, "O QUE ACONTECEU NO TURNO", "WHAT HAPPENED IN THE TURN") \
    X(S_SY_CAME, "o rato saiu daqui", "the rat came from here") \
    X(S_SY_REFUSED, "ação recusada ou bloqueada", "action refused or blocked") \
    X(S_SY_GAIN, "bytes ou vida ganhos", "bytes or health gained") \
    X(S_SY_DAMAGE, "dano recebido", "damage taken") \
    X(S_SY_FALLEN, "alguém caiu aqui", "someone fell here") \
    X(S_SY_RUIN, "ruína de construção", "ruins of a building") \
    X(S_SY_HOT, "superaqueceu", "overheated") \
    X(S_SY_HEAT, "na colônia: calor do rato", "in the colony: rat's heat") \
    X(S_SY_RAN, "no código: linha que rodou", "in the code: line that ran") \
    X(S_SY_ACTED, "no código: linha que agiu", "in the code: line that acted") \
    X(S_SY_RATS, "RATOS · letra e número do rato", "RATS · letter and rat number") \
    X(S_SY_BUG, "inseto", "bug") \
    X(S_SY_WORKS, "CONSTRUÇÕES · letra e nível", "BUILDINGS · letter and level") \
    X(S_SY_SITE, "obra: ░ ▒ ▓ progresso", "site: ░ ▒ ▓ progress") \
    X(S_SY_UNSEEN, "construção não vista", "unseen building") \
    X(S_SY_COLORS, "CORES", "COLORS") \
    X(S_SY_MINE, "seu", "yours") \
    X(S_SY_FOLLOWED, "acompanhado", "followed") \
    X(S_SY_RIVAL, "rival", "rival") \
    X(S_SY_CURSOR, "cursor", "cursor") \
    X(S_SY_TASK, "TAREFA DA RUN", "RUN TASK") \
    X(S_SY_MARK, "marca sua", "your mark") \
    X(S_SY_MARK_LIT, "marca feita", "mark done") \
    X(S_SY_MARK_RIVAL, "marca rival", "rival mark") \
    X(S_SY_RAIN, "chuva caindo", "falling rain") \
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
                        "Only %d breakpoints fit. Ctrl+B on a marked line clears it.")

#endif
