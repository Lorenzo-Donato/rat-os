#ifndef RATOS_STRINGS_EVENTS_H
#define RATOS_STRINGS_EVENTS_H

/* The strings of the Arena's events, refusals and kinds. Included by core/i18n.h only. */
#define RATOS_STRINGS_EVENTS(X) \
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
    X(S_EV_PROOF, "O módulo foi usado no turno certo: %d.", "The module was used at the right turn: %d.") \
    X(S_SLIP_WANT, "essa marca não entra na regra", "that mark is not in the rule") \
    X(S_SLIP_FIRST, "havia outra antes dela", "another one came before it") \
    X(S_SLIP_TURN, "não era o turno", "it was not the turn") \
    X(S_SLIP_ALONE, "faltou gente nas outras marcas", "the other marks were empty") \
    X(S_SLIP_GOODS, "o material não é esse", "that is not the material") \
    X(S_SLIP_SUM, "os números não dão a soma", "the numbers do not add up to it") \
    X(S_SLIP_MODULE, "O módulo foi usado fora do turno: a conta voltou a 0.", "The module was used at the wrong turn: the count is back to 0.")

#endif
