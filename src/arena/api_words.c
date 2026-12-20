/* The API as the game tells it: one row per word, in the order of the
 * host: functions, constants and callbacks. The editor takes name, usage
 * and tone from here; the F4 catalog and the word cards take the help;
 * word_help() takes the kind and value of the words whose numbers come
 * from the arena. Generated once from the old tables, now the only one. */
#include "arena/api_words.h"

#include <string.h>

#include "arena/bot.h"

static const ApiWord table[] = {
    /* the functions */
    {.name = "my_id", .usage = "my_id()", .tone = HL_API, .help = {"O número deste rato. Não muda nunca: serve para dividir tarefas.", "This rat's number. It never changes: good for splitting tasks."}},
    {.name = "my_x", .usage = "my_x()", .tone = HL_API, .help = {"A coluna deste rato, a partir de 0 à esquerda.", "This rat's column, from 0 at the left."}},
    {.name = "my_y", .usage = "my_y()", .tone = HL_API, .help = {"A linha deste rato, a partir de 0 em cima.", "This rat's row, from 0 at the top."}},
    {.name = "my_hp", .usage = "my_hp()", .tone = HL_API, .help = {"A vida deste rato.", "This rat's health."}},
    {.name = "my_cargo", .usage = "my_cargo()", .tone = HL_API, .help = {"Quanto este rato carrega.", "How much this rat carries."}},
    {.name = "cargo_max", .usage = "cargo_max()", .tone = HL_API, .help = {"Quanto este rato pode carregar. Uma mochila aumenta.", "How much this rat can carry. A bag adds to it."}},
    {.name = "turn", .usage = "turn()", .tone = HL_API, .help = {"O turno atual.", "The current turn."}},
    {.name = "map_width", .usage = "map_width()", .tone = HL_API, .help = {"Quantas colunas o mapa tem.", "How many columns the map has."}},
    {.name = "map_height", .usage = "map_height()", .tone = HL_API, .help = {"Quantas linhas o mapa tem.", "How many rows the map has."}},
    {.name = "nest_x", .usage = "nest_x()", .tone = HL_API, .help = {"A coluna do ninho desta colônia.", "The column of this colony's nest."}},
    {.name = "nest_y", .usage = "nest_y()", .tone = HL_API, .help = {"A linha do ninho desta colônia.", "The row of this colony's nest."}},
    {.name = "stored", .usage = "stored()", .tone = HL_API, .help = {"Bytes no ninho. Parados, valem metade no fim.", "Bytes in the nest. Idle, they are worth half at the end."}},
    {.name = "goal", .usage = "goal()", .tone = HL_API, .help = {"Na Arena, quantos bytes o campo pede. Na batalha não há meta: devolve 0.", "In the Arena, how many bytes the field asks for. A battle has no goal: it returns 0."}},
    {.name = "look", .usage = "look(x, y)", .tone = HL_API, .help = {"O que há na célula, do que a colônia já viu: FLOOR, WALL, CRUMBS, GROVE, HEAP, NEST, BUILDING, UNKNOWN...", "What is on the cell, from what the colony has seen: FLOOR, WALL, CRUMBS, GROVE, HEAP, NEST, BUILDING, UNKNOWN..."}, .example = "if (look(my_x() + 1, my_y()) == WALL) {\n    move(SOUTH);\n}", .inside = {"A colônia lembra o que já viu de cada célula, mesmo depois que o rato sai de perto. Um rato enxerga 3 passos (distância de Manhattan).", "The colony remembers what it has seen of each cell, even after the rat walks away. A rat sees 3 steps (Manhattan distance)."}, .related = "crumbs, unit_at, my_x"},
    {.name = "crumbs", .usage = "crumbs(x, y)", .tone = HL_API, .help = {"Quantos bytes sobram no depósito à vista em (x, y).", "How many bytes are left in the deposit in sight at (x, y)."}},
    {.name = "unit_at", .usage = "unit_at(x, y)", .tone = HL_API, .help = {"Quem está na célula à vista: NOBODY, ALLY ou ENEMY.", "Who is on the cell in sight: NOBODY, ALLY or ENEMY."}},
    {.name = "move", .usage = "move(dir)", .tone = HL_MOVE, .help = {"Anda uma célula. Gasta 1 de fôlego, 2 com carga pesada.", "Walks one cell. Takes 1 breath, 2 with a heavy load."}, .example = "move(EAST);", .inside = {"O pedido é registrado agora e conferido pela simulação: parede, célula disputada ou fôlego curto são recusados com motivo. Nas batalhas custa 1 de fôlego (2 com carga pesada, 0 com botas boas).", "The request is recorded now and checked by the simulation: a wall, a contested cell or short breath are refused with a reason. In battles it costs 1 breath (2 with a heavy load, 0 with good boots)."}, .related = "my_x, my_y, look, breath"},
    {.name = "gather", .usage = "gather(dir)", .tone = HL_CARGO, .help = {"Pega 1 do depósito ao lado: migalha, madeira ou sucata. Custa um turno e 1 de fôlego.", "Takes 1 from the deposit beside it: crumb, wood or scrap. Costs a turn and 1 breath."}, .example = "gather(EAST);", .inside = {"Só da célula vizinha, com depósito e espaço na carga. Cada rato pede uma ação por turno.", "Only from the neighbouring cell, with a deposit and room in the load. Each rat asks for one action per turn."}, .related = "drop, my_cargo, cargo_max"},
    {.name = "drop", .usage = "drop(dir)", .tone = HL_CARGO, .help = {"Entrega tudo no ninho, num armazém ou num cano ligado.", "Delivers everything to the nest, a store or a connected pipe."}, .example = "drop(WEST);", .inside = {"O ninho tem de estar na célula vizinha. Entregar devolve fôlego.", "The nest must be in the neighbouring cell. Delivering gives breath back."}, .related = "gather, stored"},
    {.name = "attack", .usage = "attack(dir)", .tone = HL_FIGHT, .help = {"Morde quem está nessa direção. Custa 2 de fôlego.", "Bites whoever is in that direction. Costs 2 breath."}, .example = "if (unit_at(my_x() + 1, my_y()) == ENEMY) {\n    attack(EAST);\n}", .inside = {"O dano depende da classe (my_kind()). Custa 2 de fôlego.", "The damage depends on the class (my_kind()). It costs 2 breath."}, .related = "unit_at, my_kind, aim"},
    {.name = "recall", .usage = "recall(i)", .tone = HL_API, .help = {"Lê a gaveta i deste rato, de 0 a 7. Começa em 0.", "Reads this rat's slot i, 0 to 7. It starts at 0."}, .example = "int fase = recall(0);", .inside = {"Cada rato vê só a sua memória, e ela dura entre os turnos. Tudo começa em 0.", "Each rat sees only its own memory, and it lasts between turns. Everything starts at 0."}, .related = "remember, memory_slots"},
    {.name = "remember", .usage = "remember(i, value)", .tone = HL_API, .help = {"Guarda um número na gaveta i deste rato, de 0 a 7, para os próximos turnos.", "Keeps a number in this rat's slot i, 0 to 7, for the next turns."}, .example = "remember(0, recall(0) + 1);", .inside = {"Cada rato tem a sua memória: 8 inteiros, até 24 com um caderno, zerados no começo da partida. Em on_colony_turn não há rato, então remember não grava: use share().", "Each rat has its own memory: 8 integers, up to 24 with a notebook, zeroed when the match starts. In on_colony_turn there is no rat, so remember writes nothing: use share()."}, .related = "recall, memory_slots, shared"},
    {.name = "my_kind", .usage = "my_kind()", .tone = HL_API, .help = {"A classe deste rato: WORKER, SCOUT...", "This rat's class: WORKER, SCOUT..."}},
    {.name = "nearest_x", .usage = "nearest_x(what)", .tone = HL_API, .help = {"A coluna do mais perto que a colônia conhece: CRUMBS, GROVE, HEAP, WALL, um tipo de obra... ou -1.", "The column of the nearest one the colony knows: CRUMBS, GROVE, HEAP, WALL, a kind of work... or -1."}},
    {.name = "nearest_y", .usage = "nearest_y(what)", .tone = HL_API, .help = {"A linha do mais perto que a colônia conhece, ou -1.", "The row of the nearest one the colony knows, or -1."}},
    {.name = "enemy_x", .usage = "enemy_x()", .tone = HL_API, .help = {"A coluna do inimigo à vista mais perto, ou -1.", "The column of the nearest enemy in sight, or -1."}},
    {.name = "enemy_y", .usage = "enemy_y()", .tone = HL_API, .help = {"A linha do inimigo à vista mais perto, ou -1.", "The row of the nearest enemy in sight, or -1."}},
    {.name = "building_at", .usage = "building_at(x, y)", .tone = HL_API, .help = {"O tipo da obra em (x, y); negativo se é do rival; 0 se não há.", "The kind of work at (x, y); negative if it is the rival's; 0 if none."}},
    {.name = "work_left", .usage = "work_left(x, y)", .tone = HL_API, .help = {"Quanto falta para a obra em (x, y) ficar pronta.", "How much is left until the work at (x, y) is ready."}},
    {.name = "count", .usage = "count(kind)", .tone = HL_API, .help = {"Quantos desse tipo a colônia tem, prontos ou vivos.", "How many of that kind the colony has, finished or alive."}},
    {.name = "price", .usage = "price(kind)", .tone = HL_API, .help = {"Os bytes que o próximo desse tipo custa agora.", "The bytes the next one of that kind costs now."}},
    {.name = "population", .usage = "population()", .tone = HL_API, .help = {"Ratos vivos desta colônia.", "Living rats of this colony."}},
    {.name = "population_max", .usage = "population_max()", .tone = HL_API, .help = {"Quantos ratos a colônia sustenta. Fazendas e estalagens aumentam.", "How many rats the colony feeds. Farms and inns add to it."}},
    {.name = "nest_hp", .usage = "nest_hp()", .tone = HL_API, .help = {"A vida do ninho. Em 0, acabou.", "The nest's health. At 0 it is over."}},
    {.name = "debt", .usage = "debt()", .tone = HL_API, .help = {"Dívida de memória, em %: cada malloc sem free tira passos de todos.", "Memory debt, in %: every malloc without free takes steps from everyone."}},
    {.name = "knows", .usage = "knows(tech)", .tone = HL_API, .help = {"1 se a colônia já pesquisou isso.", "1 if the colony has researched that."}},
    {.name = "route", .usage = "route(x, y)", .tone = HL_API, .help = {"A direção do caminho mais curto até (x, y), ou -1. Exige CARTOGRAPHY, e cala na interferência.", "The direction of the shortest way to (x, y), or -1. Needs CARTOGRAPHY, and goes quiet in a jamming."}},
    {.name = "shared", .usage = "shared(i)", .tone = HL_API, .help = {"Lê a posição i do mural da colônia, que todos os ratos veem.", "Reads place i of the colony's board, which every rat sees."}, .example = "if (shared(0) == 0) {\n    share(0, my_id());\n}", .inside = {"Lê o mesmo mural que share() escreve. Índice fora da faixa para o programa com erro; acima de 255 só o que foi pedido com grab().", "Reads the same board that share() writes. An index out of range stops the program with an error; past 255, only what was asked for with grab()."}, .related = "share, grab"},
    {.name = "share", .usage = "share(i, value)", .tone = HL_API, .help = {"Escreve na posição i do mural da colônia. As 256 primeiras são livres; as outras vêm de grab().", "Writes place i of the colony's board. The first 256 are free; the others come from grab()."}, .example = "share(0, 42);\nint valor = shared(0);", .inside = {"O mural é um vetor de 256 inteiros guardado na colônia, e todos os ratos leem e escrevem os mesmos lugares. Um ARCHIVE pronto empresta mais pedaços, pedidos com grab(). Ele dura a partida inteira.", "The board is a 256-integer array kept by the colony, and every rat reads and writes the same places. A finished ARCHIVE lends more pieces, asked for with grab(). It lasts the whole match."}, .related = "shared, grab, release"},
    {.name = "build", .use = USE_COLONY, .usage = "build(dir, kind)", .tone = HL_CARGO, .help = {"Começa ou continua uma obra ao lado. O preço sai do ninho no começo; numa pronta, sobe o nível.", "Starts or goes on with a work beside it. The price leaves the nest at the start; on a finished one, raises its level."}},
    {.name = "repair", .use = USE_COLONY, .usage = "repair(dir)", .tone = HL_CARGO, .help = {"Repara obra ou ninho (1 madeira em batalha livre), limpa corrupção ou, com médico, cura aliado.", "Mends a work or nest (1 wood in free battles), clears corruption or, for medics, heals allies."}},
    {.name = "recruit", .use = USE_COLONY, .usage = "recruit(kind)", .tone = HL_CARGO, .help = {"Em on_colony_turn: pede um rato novo ao ninho. Mais ratos, mais manutenção a cada 20 turnos.", "In on_colony_turn: asks the nest for a new rat. More rats, more upkeep every 20 turns."}},
    {.name = "research", .use = USE_COLONY, .usage = "research(tech)", .tone = HL_CARGO, .help = {"Em on_colony_turn, com um LAB pronto: aprende CARTOGRAPHY, BIG_CHEEKS, SHARP_TEETH ou FAST_CLOCK.", "In on_colony_turn, with a finished LAB: learns CARTOGRAPHY, BIG_CHEEKS, SHARP_TEETH or FAST_CLOCK."}},
    {.name = "dig", .use = USE_COLONY, .usage = "dig(dir)", .tone = HL_MOVE, .help = {"Cava a parede: ela vira chão e rende pedra. Também abre caminho para o rival. Custa 2 de fôlego por turno.", "Digs the wall: it becomes floor and gives stone. It also opens a way for the rival. Costs 2 breath a turn."}},
    {.name = "piped", .usage = "piped(x, y)", .tone = HL_API, .help = {"1 se o cano em (x, y) chega ao ninho ou a um armazém.", "1 if the pipe at (x, y) reaches the nest or a store."}},
    {.name = "event", .usage = "event()", .tone = HL_API, .help = {"O evento desta rodada: CALM, COLD, JAMMING...", "This round's event: CALM, COLD, JAMMING..."}},
    {.name = "next_event", .usage = "next_event()", .tone = HL_API, .help = {"O evento da próxima rodada, com um RADAR pronto; senão, -1.", "The next round's event, with a finished RADAR; otherwise, -1."}},
    {.name = "round_left", .usage = "round_left()", .tone = HL_API, .help = {"Turnos até a rodada virar.", "Turns until the round turns."}},
    {.name = "charge", .usage = "charge()", .tone = HL_API, .help = {"A carga para feitiços. Programas que pensam pouco ganham mais.", "The charge for spells. Programs that think little earn more."}, .example = "if (charge() >= spell_price(SHIELD)) {\n    cast(SHIELD);\n}", .inside = {"Máximo de 20. A cada 8 turnos a colônia ganha o que economizou pensando: 1 de carga com média abaixo de 350 passos por rato, 2 abaixo de 200; o 2 também rende 1 byte. Cada coisa nova no repertório rende mais 1.", "At most 20. Every 8 turns the colony gains what it saved by thinking: 1 charge with an average below 350 steps per rat, 2 below 200; the 2 also yields 1 byte. Each new thing in the repertoire yields 1 more."}, .related = "spell_price, cast, spell"},
    {.name = "spell", .usage = "spell()", .tone = HL_API, .help = {"O seu feitiço em vigor, ou 0.", "Your spell in force, or 0."}, .example = "if (spell() == FLOW) {\n    gather(EAST);\n}", .inside = {"O feitiço da sua colônia que ainda dura, ou 0. Um novo toma o lugar do anterior; SWEEP age na hora e não fica.", "The spell of your colony still lasting, or 0. A new one takes the place of the one before; SWEEP acts at once and does not stay."}, .related = "rival_spell, spell_price, formed"},
    {.name = "rival_spell", .usage = "rival_spell()", .tone = HL_API, .help = {"O feitiço do rival em vigor, ou 0.", "The rival's spell in force, or 0."}, .example = "if (rival_spell() == RUSH) {\n    stay();\n}", .inside = {"O do rival, ou 0: dá para ver o que ele lançou sem esperar o aviso on_enemy_spell.", "The rival's, or 0: it shows what it cast without waiting for the on_enemy_spell notice."}, .related = "spell, on_enemy_spell, RUSH"},
    {.name = "spell_price", .usage = "spell_price(spell)", .tone = HL_API, .help = {"Quanta carga o feitiço custa agora. Sobe 2 a cada uso.", "How much charge the spell costs now. It goes up 2 with each use."}, .example = "int preco = spell_price(FORK);", .inside = {"O preço base é 3 para FLOW, SHIELD e SWEEP, 4 para RUSH e 6 para FORK, mais 2 por cada lançamento anterior desse feitiço pela sua colônia.", "The base price is 3 for FLOW, SHIELD and SWEEP, 4 for RUSH and 6 for FORK, plus 2 for each earlier cast of that spell by your colony."}, .related = "charge, cast, spell"},
    {.name = "formed", .usage = "formed(spell)", .tone = HL_API, .help = {"1 se há ratos no desenho desse feitiço agora.", "1 if rats stand in that spell's pattern now."}, .example = "if (formed(SHIELD)) {\n    cast(SHIELD);\n}", .inside = {"Contam ratos vivos e parados, em qualquer das formas do desenho e em qualquer rotação; atordoado não conta. O manual mostra o desenho de cada feitiço.", "Living, still rats count, in any of the pattern's shapes and any rotation; a stunned one does not. The handbook shows each spell's shape."}, .related = "cast, spell, FLOW"},
    {.name = "cast", .use = USE_COLONY, .usage = "cast(spell)", .tone = HL_FIGHT, .help = {"Em on_colony_turn: lança um feitiço, se os ratos estiverem no desenho e houver carga.", "In on_colony_turn: casts a spell, if rats stand in its pattern and there is charge."}, .example = "if (formed(FLOW) && charge() >= spell_price(FLOW)) {\n    cast(FLOW);\n}", .inside = {"Só em on_colony_turn e com o módulo Feitiços. O primeiro cast do turno vale; precisa do desenho formado e da carga, e o preço sai na hora.", "Only in on_colony_turn, with the module Spells. The first cast of the turn counts; it needs the pattern formed and the charge, and the price leaves at once."}, .related = "formed, spell_price, charge"},
    {.name = "train", .use = USE_COLONY, .usage = "train(dir, kind)", .tone = HL_CARGO, .help = {"Um operário aprende um ofício ao lado do ninho, por metade do preço da classe. Não tem volta.", "A worker learns a trade beside the nest, for half of the class's price. There is no way back."}},
    {.name = "train_price", .usage = "train_price(kind)", .tone = HL_API, .help = {"Quanto custa aprender o ofício dessa classe.", "What learning that class's trade costs."}},
    {.name = "steps_left", .usage = "steps_left()", .tone = HL_API, .help = {"Passos da RatVM que sobram neste turno.", "RatVM steps left this turn."}},
    {.name = "heat", .usage = "heat()", .tone = HL_API, .help = {"A cabeça deste rato, de 0 a 100. Pensar muito esquenta; em 100 ele perde um turno.", "This rat's head, 0 to 100. Thinking hard heats it; at 100 it loses a turn."}},
    {.name = "stock", .usage = "stock(material)", .tone = HL_API, .help = {"Quanto há de BYTES, WOOD, STONE ou SCRAP no ninho.", "How much BYTES, WOOD, STONE or SCRAP is in the nest."}},
    {.name = "cost", .usage = "cost(kind, material)", .tone = HL_API, .help = {"Quanto de um material o próximo desse tipo custa agora: cost(FARM, WOOD).", "How much of a material the next one of that kind costs now: cost(FARM, WOOD)."}},
    {.name = "affordable", .usage = "affordable(kind)", .tone = HL_API, .help = {"1 se o ninho tem todos os materiais para o próximo desse tipo.", "1 if the nest has every material for the next one of that kind."}},
    {.name = "left_at", .usage = "left_at(x, y)", .tone = HL_API, .help = {"Quanto sobra no depósito à vista em (x, y): migalhas, bosque ou monte. Um bosque vazio não cresce mais.", "How much is left in the deposit in sight at (x, y): crumbs, grove or heap. An empty grove never grows back."}},
    {.name = "my_load", .usage = "my_load()", .tone = HL_API, .help = {"O que este rato carrega: BYTES, WOOD, STONE ou SCRAP. Um material por vez.", "What this rat carries: BYTES, WOOD, STONE or SCRAP. One material at a time."}},
    {.name = "breath", .usage = "breath()", .tone = HL_API, .help = {"O fôlego que sobra. Andar e trabalhar gastam; um turno parado devolve 4, ao lado de uma estalagem 12, e entregar no ninho, 10.", "Breath left. Walking and working spend it; a turn standing still gives 4 back, beside an inn 12, and delivering to the nest, 10."}, .example = "if (breath() < 2) {\n    return;\n}", .inside = {"Nas batalhas, cada ação gasta fôlego; um turno parado devolve 4 (mais ao lado de uma estalagem). Nos campos da trilha não há fôlego.", "In battles, every action spends breath; an idle turn gives 4 back (more beside an inn). The trail fields have no breath."}, .related = "breath_max, move, attack"},
    {.name = "breath_max", .usage = "breath_max()", .tone = HL_API, .help = {"O fôlego desta classe, cheio.", "This class's full breath."}},
    {.name = "my_item", .usage = "my_item()", .tone = HL_API, .help = {"O que este rato veste, ou 0.", "What this rat wears, or 0."}},
    {.name = "aim", .usage = "aim()", .tone = HL_API, .help = {"A direção em que um ataque acertaria um inimigo agora, ou -1. O atirador alcança 3 casas.", "The direction in which an attack would hit an enemy now, or -1. A slinger reaches 3 cells."}},
    {.name = "salvage", .use = USE_COLONY, .usage = "salvage(dir)", .tone = HL_CARGO, .help = {"Desmonta uma obra sua ao lado. Metade do material volta; o resto se perde.", "Takes apart a work of yours beside it. Half of the material comes back; the rest is lost."}},
    {.name = "equip", .use = USE_COLONY, .usage = "equip(dir, item)", .tone = HL_CARGO, .help = {"Veste uma peça do ninho, ao lado dele ou da oficina. Cada rato usa uma só, e trocar custa um turno.", "Puts on a piece from the nest, beside it or a workshop. Each rat wears only one, and changing costs a turn."}},
    {.name = "craft", .use = USE_COLONY, .usage = "craft(item)", .tone = HL_CARGO, .help = {"Em on_colony_turn, com uma WORKSHOP pronta: põe uma peça na bancada. Uma por vez.", "In on_colony_turn, with a finished WORKSHOP: puts a piece on the bench. One at a time."}},
    {.name = "crafting", .usage = "crafting()", .tone = HL_API, .help = {"A peça que está na bancada, ou 0.", "The piece on the bench, or 0."}},
    {.name = "items", .usage = "items(item)", .tone = HL_API, .help = {"Quantas dessa peça esperam no ninho.", "How many of that piece wait in the nest."}},
    {.name = "adopt", .use = USE_COLONY, .usage = "adopt(vocation)", .tone = HL_CARGO, .help = {"Em on_colony_turn, até o turno 15, uma vez só: escolhe a vocação da colônia.", "In on_colony_turn, until turn 15, only once: chooses the colony's vocation."}},
    {.name = "vocation", .usage = "vocation()", .tone = HL_API, .help = {"A vocação escolhida, ou 0.", "The vocation chosen, or 0."}},
    {.name = "grab", .usage = "grab(n)", .tone = HL_API, .help = {"Como malloc, no mural: pede n inteiros do arquivo e responde onde começam, ou -1. Cada 32 em uso custam 1 byte de manutenção.", "Like malloc, on the board: asks for n integers of the archive and answers where they begin, or -1. Every 32 in use cost 1 byte of upkeep."}},
    {.name = "release", .usage = "release(i)", .tone = HL_API, .help = {"Como free: devolve o pedaço do arquivo que começa em i.", "Like free: gives back the piece of the archive that begins at i."}},
    {.name = "monument_left", .usage = "monument_left()", .tone = HL_API, .help = {"Turnos até o seu monumento vencer, ou -1.", "Turns until your monument wins, or -1."}},
    {.name = "rival_monument", .usage = "rival_monument()", .tone = HL_API, .help = {"Turnos até o monumento rival vencer, ou -1. Se responder um número, é hora de ir derrubar.", "Turns until the rival's monument wins, or -1. If it answers a number, it is time to go and bring it down."}},
    {.name = "monument_x", .usage = "monument_x()", .tone = HL_API, .help = {"A coluna do monumento rival pronto, ou -1.", "The column of the rival's finished monument, or -1."}},
    {.name = "monument_y", .usage = "monument_y()", .tone = HL_API, .help = {"A linha do monumento rival pronto, ou -1.", "The row of the rival's finished monument, or -1."}},
    {.name = "marks", .use = USE_RUN, .usage = "marks()", .tone = HL_API, .help = {"Quantas marcas a tarefa da rodada pôs no mapa para a sua colônia.", "How many marks the round's task put on the map for your colony."}},
    {.name = "mark_x", .use = USE_RUN, .usage = "mark_x(i)", .tone = HL_API, .help = {"A coluna da marca i, a partir da 0.", "The column of mark i, from 0."}},
    {.name = "mark_y", .use = USE_RUN, .usage = "mark_y(i)", .tone = HL_API, .help = {"A linha da marca i.", "The row of mark i."}},
    {.name = "mark_value", .use = USE_RUN, .usage = "mark_value(i)", .tone = HL_API, .help = {"O número da marca i. O que fazer com ele, só a regra da rodada diz, e ela não está aqui: leia e escreva.", "The number of mark i. Only the round's rule tells what to do with it, and it is not here: read it and write it."}},
    {.name = "mark_done", .use = USE_RUN, .usage = "mark_done(i)", .tone = HL_API, .help = {"1 se a marca i já foi apertada. Numa encomenda, quanto já foi levado até ela.", "1 if mark i was already pressed. In a supply, how much was taken to it."}},
    {.name = "mark_taken", .use = USE_RUN, .usage = "mark_taken(i)", .tone = HL_API, .help = {"1 se há um rato da sua colônia em cima da marca i.", "1 if a rat of your colony stands on mark i."}},
    {.name = "task_open", .use = USE_RUN, .usage = "task_open()", .tone = HL_API, .help = {"1 enquanto a sua colônia não resolveu a tarefa da rodada.", "1 while your colony has not solved the round's task."}},
    {.name = "press", .use = USE_RUN, .usage = "press()", .tone = HL_CARGO, .help = {"O rato aperta a marca em que está. Errado apaga as marcas e fere.", "The rat presses the mark it stands on. Wrong puts the marks out and hurts."}},
    {.name = "stay", .usage = "stay()", .tone = HL_MOVE, .help = {"O rato fica parado de propósito e descansa. Conta como a ação do turno: nada mais é chamado para ele.", "The rat stays put on purpose and rests. It counts as the turn's action: nothing else is called for it."}},
    {.name = "toward", .use = USE_RUN, .usage = "toward(x, y)", .tone = HL_API, .help = {"Só numa run: a direção do primeiro passo até (x, y), contornando paredes, se fica a até 20 passos. -1 se é longe ou não há caminho.", "Runs only: the direction of the first step to (x, y), around walls, if it is within 20 steps. -1 if it is far or there is no way."}},
    {.name = "finds", .usage = "finds()", .tone = HL_API, .help = {"Quantos objetos no chão a colônia conhece. Com i de 0 a finds() - 1, find_x(i) e as outras falam de cada um, do mais perto do ninho ao mais longe.", "How many things on the ground the colony knows of. With i from 0 to finds() - 1, find_x(i) and the others tell of each, from the nearest to the nest on."}},
    {.name = "find_x", .usage = "find_x(i)", .tone = HL_API, .help = {"A coluna do objeto i.", "The column of object i."}},
    {.name = "find_y", .usage = "find_y(i)", .tone = HL_API, .help = {"A linha do objeto i.", "The row of object i."}},
    {.name = "find_item", .usage = "find_item(i)", .tone = HL_API, .help = {"O que é o objeto i: BAG, LAMP, FLASK...", "What object i is: BAG, LAMP, FLASK..."}},
    {.name = "find_grade", .usage = "find_grade(i)", .tone = HL_API, .help = {"O grau do objeto i, de 0, comum, a 3, o melhor.", "The grade of object i, from 0, plain, to 3, the best."}},
    {.name = "my_grade", .usage = "my_grade()", .tone = HL_API, .help = {"O grau do que este rato veste, de 0 a 3.", "The grade of what this rat wears, from 0 to 3."}},
    {.name = "grade", .usage = "grade(item)", .tone = HL_API, .help = {"O melhor grau dessa peça no ninho, de 0 a 3, ou -1 se não há nenhuma.", "The best grade of that item in the nest, from 0 to 3, or -1 if there is none."}},
    {.name = "gives", .usage = "gives(item, grade)", .tone = HL_API, .help = {"Quanto uma peça dá nesse grau: gives(BLADE, 2) é o dano a mais. Cada peça mede uma coisa, e os números de duas peças não se comparam.", "How much an item gives at that grade: gives(BLADE, 2) is the extra damage. Each item measures one thing, and the numbers of two items do not compare."}},
    {.name = "memory_slots", .usage = "memory_slots()", .tone = HL_API, .help = {"Quantos inteiros este rato guarda agora: 8, e mais com um caderno.", "How many integers this rat keeps now: 8, and more with a notebook."}},
    {.name = "hand", .use = USE_COLONY, .usage = "hand(dir)", .tone = HL_CARGO, .help = {"Entrega o que veste ao ninho, à oficina ou a um dos nossos ao lado. O colega devolve o que vestia. Gasta o turno.", "Hands over what it wears to the nest, the workshop or one of ours beside it. The other gives back what it wore. Takes the turn."}},
    {.name = "traps", .usage = "traps()", .tone = HL_API, .help = {"Quantas armadilhas a colônia conhece. Com i de 0 a traps() - 1, trap_x(i), trap_y(i) e trap_kind(i) falam de cada uma, da mais perto do ninho à mais longe.", "How many traps the colony knows of. With i from 0 to traps() - 1, trap_x(i), trap_y(i) and trap_kind(i) tell of each, from the nearest to the nest on."}, .example = "if (traps() > 0) {\n    int x = trap_x(0);\n    int y = trap_y(0);\n    if (x == my_x() && y == my_y()) {\n        stay();\n    }\n}", .inside = {"A lista vai da mais perto do ninho à mais longe, e só tem o que a colônia conhece: as que alguém viu e as suas. Uma armadilha gasta ou desarmada sai dela.", "The list goes from the nearest to the nest to the farthest, and holds only what the colony knows: those somebody saw and your own. A spent or disarmed trap leaves it."}, .related = "trap_x, trap_y, trap_kind"},
    {.name = "trap_x", .usage = "trap_x(i)", .tone = HL_API, .help = {"A coluna da armadilha i.", "The column of trap i."}, .example = "if (trap_x(0) == my_x()) {\n    stay();\n}", .inside = {"A coluna da armadilha i da lista de traps().", "The column of trap i in the traps() list."}, .related = "trap_y, traps"},
    {.name = "trap_y", .usage = "trap_y(i)", .tone = HL_API, .help = {"A linha da armadilha i.", "The row of trap i."}, .example = "if (trap_y(0) == my_y()) {\n    stay();\n}", .inside = {"A linha da armadilha i da lista de traps().", "The row of trap i in the traps() list."}, .related = "trap_x, traps"},
    {.name = "trap_kind", .usage = "trap_kind(i)", .tone = HL_API, .help = {"Qual é a armadilha i: SPIKE, GLUE, THIEF, STEAM, NOISE ou ROT. Negativo se é da colônia, e essas não pegam os nossos.", "Which trap i is: SPIKE, GLUE, THIEF, STEAM, NOISE or ROT. Negative if it is the colony's, and those do not catch ours."}, .example = "int kind = trap_kind(0);\nif (kind > 0) {\n    stay();\n}", .inside = {"Positivo: não é da sua colônia, e pega qualquer um. Negativo: é sua, e os seus ratos passam por cima sem cair nela.", "Positive: not your colony's, and it catches anyone. Negative: yours, and your rats walk over it without setting it off."}, .related = "trap_at, traps"},
    {.name = "trap_at", .usage = "trap_at(x, y)", .tone = HL_API, .help = {"A armadilha que a colônia sabe que há em (x, y), negativa se é nossa, ou 0. Escondida, responde 0: só se descobre chegando perto. route() não desvia delas.", "The trap the colony knows is at (x, y), negative if ours, or 0. A hidden one answers 0: one is found only by coming near. route() does not go around them."}, .example = "if (trap_at(my_x() + 1, my_y()) > 0) {\n    disarm(EAST);\n}", .inside = {"Um rato descobre uma armadilha chegando perto dela: 1 célula de distância, 2 para batedor; a lanterna soma 1. Pisar nela também a revela, se o rato sobreviver.", "A rat finds a trap by coming near it: 1 cell away, 2 for a scout; a lamp adds 1. Stepping on it also reveals it, if the rat lives."}, .related = "trap_kind, disarm"},
    {.name = "trap_cost", .usage = "trap_cost(trap)", .tone = HL_API, .help = {"Quanta sucata custa armar uma desse tipo.", "How much scrap setting one of that kind costs."}, .example = "if (stock(SCRAP) >= trap_cost(SPIKE)) {\n    set_trap(EAST, SPIKE);\n}", .inside = {"SPIKE, GLUE e STEAM custam 2 de sucata; THIEF e NOISE, 3; ROT, 4.", "SPIKE, GLUE and STEAM cost 2 scrap; THIEF and NOISE, 3; ROT, 4."}, .related = "set_trap, stock"},
    {.name = "jammed", .usage = "jammed()", .tone = HL_API, .help = {"Turnos que faltam para os sentidos deste rato voltarem, depois de uma armadilha de ruído. Até lá ele vê só ao lado, e nearest_x e route respondem -1.", "Turns until this rat's senses come back, after a noise trap. Until then it sees only beside it, and nearest_x and route answer -1."}, .example = "if (jammed() > 0) {\n    stay();\n}", .inside = {"Uma armadilha de ruído cega por 10 turnos; cada turno tira 1. Enquanto durar, o rato enxerga só as células ao lado e as buscas respondem -1.", "A noise trap blinds for 10 turns; each turn takes 1. While it lasts, the rat sees only the cells beside it and the searches answer -1."}, .related = "nearest_x, route, NOISE"},
    {.name = "disarm", .usage = "disarm(dir)", .tone = HL_CARGO, .help = {"Desarma uma armadilha conhecida ao lado e rende 1 de sucata. Engenheiro e minerador nunca erram; os outros, uma vez em três, disparam a armadilha em si mesmos.", "Disarms a known trap beside it and gives 1 scrap. Engineers and miners never fail; the others, one time in three, set it off on themselves."}, .example = "disarm(EAST);", .inside = {"Rende 1 de sucata, venha de quem vier. Engenheiro, minerador e as armadilhas da própria colônia nunca erram; os outros, uma vez em três, disparam a armadilha em si mesmos antes de desarmá-la.", "It gives 1 scrap, whoever set it. Engineers, miners and the colony's own traps never fail; the others, one time in three, set it off on themselves before disarming it."}, .related = "traps, trap_at"},
    {.name = "set_trap", .use = USE_COLONY, .usage = "set_trap(dir, trap)", .tone = HL_CARGO, .help = {"Só na batalha: arma uma armadilha no chão vazio ao lado, paga com sucata do ninho. Ela não pega os nossos, e o rival só a vê chegando perto.", "Battles only: sets a trap on the empty floor beside it, paid with scrap from the nest. It does not catch ours, and the rival sees it only by coming near."}, .example = "set_trap(EAST, SPIKE);", .inside = {"Chão vazio ao lado, sucata no ninho e o limite de armadilhas. Nas partidas com campo completo, 4 turnos entre uma e outra e nenhuma a menos de 1 casa de outra sua. A armadilha armada não pega os seus ratos.", "Empty floor beside it, scrap in the nest and the trap limit. In matches with the full field, 4 turns between one and the next and none within 1 cell of another of yours. A set trap does not catch your own rats."}, .related = "trap_cost, disarm, traps"},
    {.name = "species_at", .usage = "species_at(x, y)", .tone = HL_API, .help = {"Espécie visível, 0 sem inseto, -1 fora da visão.", "Visible species, 0 for no insect, -1 outside sight."}},
    {.name = "hive_at", .usage = "hive_at(x, y)", .tone = HL_API, .help = {"Ninho visível de insetos, nível + 1. 0 sem ninho, -1 fora da visão.", "Visible hive level + 1. Zero for no hive, -1 outside sight."}},
    {.name = "ally_kind", .usage = "ally_kind(x, y)", .tone = HL_API, .help = {"Classe do aliado visível, ou 0. Use com hand(dir).", "Visible ally class, or 0. Use with hand(dir)."}},
    {.name = "ally_item", .usage = "ally_item(x, y)", .tone = HL_API, .help = {"Peça do aliado visível ou 0.", "Visible ally equipment or 0."}},
    {.name = "components", .usage = "components(species)", .tone = HL_API, .help = {"Componentes desta espécie no ninho, de 0 a 6.", "Components of this species in the nest, from 0 to 6."}},
    {.name = "hybrid", .use = USE_COLONY, .usage = "hybrid(species)", .tone = HL_CARGO, .help = {"Na oficina livre, use um componente da espécie e materiais. Ocupa o pedido de craft.", "In an idle workshop, spend one component and materials. Uses the craft order."}},
    {.name = "recycle", .use = USE_COLONY, .usage = "recycle(item)", .tone = HL_CARGO, .help = {"Desmonte a peça mais simples do estoque na oficina. Uma peça fina ensina a fabricar mais rápido.", "Dismantle the lowest grade in stock. A fine sample teaches faster production."}},
    {.name = "studied", .usage = "studied(item)", .tone = HL_API, .help = {"1 se já desmontou uma peça fina desse tipo.", "1 if a fine sample of this type was dismantled."}},
    {.name = "research_price", .usage = "research_price(tech)", .tone = HL_API, .help = {"Preço atual da pesquisa em bytes.", "Current research cost in bytes."}},
    {.name = "trap_wait", .usage = "trap_wait()", .tone = HL_API, .help = {"Turnos até poder armar de novo.", "Turns until another trap can be set."}},
    {.name = "controlled", .usage = "controlled()", .tone = HL_API, .help = {"Setores exclusivos da colônia no último turno.", "Sectors exclusively held last turn."}},
    {.name = "prosperity", .usage = "prosperity()", .tone = HL_API, .help = {"Turnos consecutivos cumprindo a meta econômica.", "Consecutive turns meeting the economic goal."}},
    {.name = "occupation", .usage = "occupation()", .tone = HL_API, .help = {"Turnos consecutivos dominando 5 dos 9 setores.", "Consecutive turns holding 5 of 9 sectors."}},
    {.name = "opening", .usage = "opening()", .tone = HL_API, .help = {"Plano aprendido do rival interno. 0 padrão, 1 defesa, 2 expansão. Para o jogador, 0.", "Built-in opening. 0 normal, 1 defense, 2 growth. Zero for the player."}},
    {.name = "genes_at", .usage = "genes_at(x, y)", .tone = HL_API, .help = {"Máscara de genes da colmeia. 0 sem genes, -1 fora da visão.", "Hive gene mask. Zero without traits, -1 outside sight."}},
    {.name = "integrity", .usage = "integrity(x, y)", .tone = HL_API, .help = {"Vida da obra visível em %. 0 sem obra visível, acima de 100 com reforço.", "Visible structure health in %. 0 if unseen or absent, above 100 if reinforced."}},
    {.name = "reinforce", .use = USE_COLONY, .usage = "reinforce(dir)", .tone = HL_CARGO, .help = {"Engenheiro em batalha livre: 1 pedra para blindar uma obra pronta e íntegra ao lado.", "Free battle engineer: spend 1 stone to brace an adjacent finished, intact structure."}},
    /* the constants */
    {.name = "SPIDER", .tone = HL_API, .help = {"Aranha, seda. Use components e hybrid.", "Spider, silk. Use components and hybrid."}},
    {.name = "TERMITE", .tone = HL_API, .help = {"Cupim, mandíbula. Use components e hybrid.", "Termite, mandible. Use components and hybrid."}},
    {.name = "BEETLE", .tone = HL_API, .help = {"Besouro, quitina. Use components e hybrid.", "Beetle, chitin. Use components and hybrid."}},
    {.name = "ANT", .tone = HL_API, .help = {"Formiga, feromônio. Use components e hybrid.", "Ant, pheromone. Use components and hybrid."}},
    {.name = "MOTH", .tone = HL_API, .help = {"Mariposa, antena. Use components e hybrid.", "Moth, antenna. Use components and hybrid."}},
    {.name = "CORRUPTOR", .tone = HL_API, .help = {"Corruptor, núcleo. Use components e hybrid.", "Corruptor, core. Use components and hybrid."}},
    {.name = "NORTH", .tone = HL_API, .help = {"A direção de cima: y diminui. Vale 0; as quatro vão de 0 a 3, e um for passa por todas.", "The way up: y goes down. It is 0; the four go from 0 to 3, and a for goes through them all."}},
    {.name = "EAST", .tone = HL_API, .help = {"A direção da direita: x aumenta. Vale 1.", "The way right: x goes up. It is 1."}},
    {.name = "SOUTH", .tone = HL_API, .help = {"A direção de baixo: y aumenta. Vale 2.", "The way down: y goes up. It is 2."}},
    {.name = "WEST", .tone = HL_API, .help = {"A direção da esquerda: x diminui. Vale 3.", "The way left: x goes down. It is 3."}},
    {.name = "UNKNOWN", .tone = HL_API, .help = {"O que look() responde de uma célula que a colônia nunca viu.", "What look() answers for a cell the colony never saw."}},
    {.name = "FLOOR", .tone = HL_API, .help = {"Chão livre: dá para andar, se não houver outro rato ali.", "Open floor: one can walk there, if no other rat is on it."}},
    {.name = "WALL", .tone = HL_API, .help = {"Parede: dig() a derruba e rende pedra. As da borda não caem.", "Wall: dig() brings it down and gives stone. Those on the edge never fall."}},
    {.name = "CRUMBS", .tone = HL_API, .help = {"Migalhas: gather() tira bytes. Acabam.", "Crumbs: gather() takes bytes. They run out."}},
    {.name = "NEST", .tone = HL_API, .help = {"O ninho da sua colônia. Não se anda em cima: drop() entrega de uma célula ao lado.", "Your colony's nest. One cannot walk on it: drop() delivers from a cell beside it."}},
    {.name = "NOBODY", .tone = HL_API, .help = {"O que unit_at() responde quando a célula à vista está vazia.", "What unit_at() answers when the cell in sight is empty."}},
    {.name = "ALLY", .tone = HL_API, .help = {"O que unit_at() responde quando há um rato da sua colônia ali.", "What unit_at() answers when a rat of your colony is there."}},
    {.name = "ENEMY", .tone = HL_API, .help = {"O que unit_at() responde quando há um rival ou um inseto ali.", "What unit_at() answers when a rival or a bug is there."}},
    {.name = "MEMORY_SLOTS", .tone = HL_API, .help = {"Quantos inteiros cada rato guarda com remember(): 8, de 0 a 7. Um caderno achado dá mais: veja memory_slots().", "How many integers each rat keeps with remember(): 8, from 0 to 7. A notebook found gives more: see memory_slots()."}},
    {.name = "BUILDING", .tone = HL_API, .help = {"Uma obra, sua ou do rival. building_at() diz qual é e de quem.", "A work, yours or the rival's. building_at() tells which and whose."}},
    {.name = "CORRUPT", .tone = HL_API, .help = {"Uma célula corrompida por um erro de memória. repair() conserta.", "A cell corrupted by a memory error. repair() mends it."}},
    {.name = "RIVAL_NEST", .tone = HL_API, .help = {"O ninho do rival. Cai com 40 de dano, e aí a batalha acaba.", "The rival's nest. It falls after 40 damage, and then the battle ends."}},
    {.name = "STORE", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_STORE},
    {.name = "FARM", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_FARM},
    {.name = "TOWER", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_TOWER},
    {.name = "BARRACKS", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_BARRACKS},
    {.name = "LAB", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_LAB},
    {.name = "RADAR", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_RADAR},
    {.name = "FENCE", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_FENCE},
    {.name = "WORKER", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_WORKER},
    {.name = "SCOUT", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_SCOUT},
    {.name = "SOLDIER", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_SOLDIER},
    {.name = "ENGINEER", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_ENGINEER},
    {.name = "CARRIER", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_CARRIER},
    {.name = "MEDIC", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_MEDIC},
    {.name = "CARTOGRAPHY", .tone = HL_API, .help_kind = HELP_TECH, .value = TECH_MAP},
    {.name = "BIG_CHEEKS", .tone = HL_API, .help_kind = HELP_TECH, .value = TECH_CHEEKS},
    {.name = "SHARP_TEETH", .tone = HL_API, .help_kind = HELP_TECH, .value = TECH_TEETH},
    {.name = "FAST_CLOCK", .tone = HL_API, .help_kind = HELP_TECH, .value = TECH_CLOCK},
    {.name = "INN", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_INN},
    {.name = "PIPE", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_PIPE},
    {.name = "CALM", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_CALM},
    {.name = "CAVE_IN", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_CAVE_IN},
    {.name = "OPENING", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_OPENING},
    {.name = "FEAST", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_FEAST},
    {.name = "DROUGHT", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_DROUGHT},
    {.name = "BLACKOUT", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_BLACKOUT},
    {.name = "JAMMING", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_JAMMING},
    {.name = "COLD", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_COLD},
    {.name = "SWARM", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_SWARM},
    {.name = "SALE", .tone = HL_API, .help_kind = HELP_ROUND, .value = ROUND_SALE},
    {.name = "FLOW", .tone = HL_API, .help_kind = HELP_SPELL, .value = SPELL_FLOW, .example = "cast(FLOW);", .inside = {"Dura 12 turnos: gather() pega 2 quando sobram 2 ou mais no depósito e cabe na carga, e o dano recebido sobe 1.", "Lasts 12 turns: gather() takes 2 when 2 or more are left in the deposit and they fit, and damage taken goes up 1."}, .related = "spell, gather"},
    {.name = "RUSH", .tone = HL_API, .help_kind = HELP_SPELL, .value = SPELL_RUSH, .example = "cast(RUSH);", .inside = {"Dura 8 turnos: a mordida ganha 2 e o rato não colhe enquanto vale.", "Lasts 8 turns: the bite gains 2 and the rat does not gather while it lasts."}, .related = "spell, attack, gather"},
    {.name = "SHIELD", .tone = HL_API, .help_kind = HELP_SPELL, .value = SPELL_SHIELD, .example = "cast(SHIELD);", .inside = {"Dura 12 turnos: o dano recebido cai 2, mas o rato não ataca enquanto vale.", "Lasts 12 turns: damage taken drops 2, but the rat does not attack while it lasts."}, .related = "spell, attack"},
    {.name = "SWEEP", .tone = HL_API, .help_kind = HELP_SPELL, .value = SPELL_SWEEP, .example = "cast(SWEEP);", .inside = {"Na hora, sem duração: cura todos os seus ratos, limpa a corrupção do seu lado, repara as suas obras, zera a sua dívida e deixa cada rato parado 2 turnos.", "At once, with no duration: it heals every rat of yours, clears the corruption on your side, mends your works, zeroes your debt and leaves each rat stunned 2 turns."}, .related = "spell, repair"},
    {.name = "FORK", .tone = HL_API, .help_kind = HELP_SPELL, .value = SPELL_FORK, .example = "cast(FORK);", .inside = {"Dura 20 turnos: chama um operário de graça ao ninho, se couber, e dobra a manutenção enquanto vale.", "Lasts 20 turns: it calls a worker to the nest for free, if there is room, and doubles upkeep while it lasts."}, .related = "spell, recruit"},
    {.name = "GROVE", .tone = HL_API, .help = {"Bosque: gather() tira madeira. Cresce 1 a cada 12 turnos, se não for raspado até o fim.", "Grove: gather() takes wood. It grows 1 every 12 turns, unless it is emptied."}},
    {.name = "HEAP", .tone = HL_API, .help = {"Monte de sucata: gather() tira sucata. Não volta.", "A heap of scrap: gather() takes scrap. It does not come back."}},
    {.name = "BYTES", .tone = HL_API, .help = {"Bytes: de migalhas e fazendas. Pagam ratos, pesquisa, manutenção e parte das obras.", "Bytes: from crumbs and farms. They pay for rats, research, upkeep and part of the works."}},
    {.name = "WOOD", .tone = HL_API, .help = {"Madeira: dos bosques. Fazendas, casas, mochilas e botas pedem.", "Wood: from groves. Farms, houses, bags and boots ask for it."}},
    {.name = "STONE", .tone = HL_API, .help = {"Pedra: de paredes cavadas. Pesa o dobro. Torres, laboratório e armaduras pedem.", "Stone: from walls dug. It weighs double. Towers, the lab and armor ask for it."}},
    {.name = "SCRAP", .tone = HL_API, .help = {"Sucata: de montes, de quem cai em combate e de obras desmontadas. Lâminas, lanternas e radares pedem.", "Scrap: from heaps, from whoever falls in a fight and from works taken apart. Blades, lamps and radars ask for it."}},
    {.name = "CLINIC", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_CLINIC},
    {.name = "KITCHEN", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_KITCHEN},
    {.name = "WORKSHOP", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_WORKSHOP},
    {.name = "ARCHIVE", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_ARCHIVE},
    {.name = "MONUMENT", .tone = HL_API, .help_kind = HELP_KIND, .value = BUILD_MONUMENT},
    {.name = "SLINGER", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_SLINGER},
    {.name = "MINER", .tone = HL_API, .help_kind = HELP_KIND, .value = UNIT_MINER},
    {.name = "BAG", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_BAG},
    {.name = "BLADE", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_BLADE},
    {.name = "ARMOR", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_ARMOR},
    {.name = "BOOTS", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_BOOTS},
    {.name = "LAMP", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_LAMP},
    {.name = "FAN", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_FAN},
    {.name = "FLASK", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_FLASK},
    {.name = "NOTES", .tone = HL_API, .help_kind = HELP_ITEM, .value = ITEM_NOTES},
    {.name = "FORESTERS", .tone = HL_API, .help_kind = HELP_VOCATION, .value = VOCATION_FORESTERS},
    {.name = "MASONS", .tone = HL_API, .help_kind = HELP_VOCATION, .value = VOCATION_MASONS},
    {.name = "TINKERS", .tone = HL_API, .help_kind = HELP_VOCATION, .value = VOCATION_TINKERS},
    {.name = "SCHOLARS", .tone = HL_API, .help_kind = HELP_VOCATION, .value = VOCATION_SCHOLARS},
    {.name = "RAIDERS", .tone = HL_API, .help_kind = HELP_VOCATION, .value = VOCATION_RAIDERS},
    {.name = "SPIKE", .tone = HL_API, .help_kind = HELP_TRAP, .value = TRAP_SPIKE, .example = "set_trap(EAST, SPIKE);", .inside = {"Fere 2 de vida quem pisa. Cada armadilha se gasta depois de 2 usos.", "Hurts whoever steps on it for 2 health. Each trap is spent after 2 uses."}, .related = "traps, trap_cost"},
    {.name = "GLUE", .tone = HL_API, .help_kind = HELP_TRAP, .value = TRAP_GLUE, .example = "set_trap(EAST, GLUE);", .inside = {"Prende quem pisa por 4 turnos: o rato fica atordoado e não age.", "Holds whoever steps on it for 4 turns: the rat is stunned and does not act."}, .related = "traps, trap_cost"},
    {.name = "THIEF", .tone = HL_API, .help_kind = HELP_TRAP, .value = TRAP_THIEF, .example = "set_trap(EAST, THIEF);", .inside = {"Toma toda a carga de quem pisa. Se a armadilha é de uma colônia, o material vai para ela; a do mapa só o perde.", "Takes the whole load of whoever steps on it. If the trap is a colony's, the material goes to it; a map's just loses it."}, .related = "traps, trap_cost"},
    {.name = "STEAM", .tone = HL_API, .help_kind = HELP_TRAP, .value = TRAP_STEAM, .example = "set_trap(EAST, STEAM);", .inside = {"Esquenta a cabeça de quem pisa em 60, até 99: em 100 o rato perde um turno.", "Heats the head of whoever steps on it by 60, up to 99: at 100 the rat loses a turn."}, .related = "traps, heat"},
    {.name = "NOISE", .tone = HL_API, .help_kind = HELP_TRAP, .value = TRAP_NOISE, .example = "set_trap(EAST, NOISE);", .inside = {"Cega quem pisa por 10 turnos: o rato vê só ao lado e nearest_x e route respondem -1.", "Blinds whoever steps on it for 10 turns: the rat sees only beside it and nearest_x and route answer -1."}, .related = "traps, jammed"},
    {.name = "ROT", .tone = HL_API, .help_kind = HELP_TRAP, .value = TRAP_ROT, .example = "set_trap(EAST, ROT);", .inside = {"Corrompe as células ao redor, menos a de onde o rato veio. Elas voltam sozinhas depois de 12 turnos, ou antes com repair.", "Rots the cells around it, except the one the rat came from. They come back by themselves after 12 turns, or sooner with repair."}, .related = "traps, repair"},
    /* the callbacks the game calls */
    {.name = "on_enemy_detected", .usage = "void on_enemy_detected(int x, int y) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama antes de on_turn_started quando alguém viu um inimigo em (x, y). A primeira ação pedida no turno é a que vale.", "The game calls it before on_turn_started when somebody saw an enemy at (x, y). The first action asked for in a turn is the one that counts."}},
    {.name = "on_resource_depleted", .usage = "void on_resource_depleted(int x, int y) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama antes de on_turn_started quando o depósito em (x, y) acabou: hora de esquecer esse lugar.", "The game calls it before on_turn_started when the deposit at (x, y) ran out: time to forget that place."}},
    {.name = "on_unit_damaged", .usage = "void on_unit_damaged(int amount) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama antes de on_turn_started quando este rato levou dano. amount diz quanto.", "The game calls it before on_turn_started when this rat was hurt. amount tells how much."}},
    {.name = "on_route_blocked", .usage = "void on_route_blocked(int dir) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama antes de on_turn_started quando este rato não conseguiu andar na direção dir: parede, obra ou outro rato.", "The game calls it before on_turn_started when this rat could not walk in direction dir: a wall, a work or another rat."}},
    {.name = "on_inventory_full", .usage = "void on_inventory_full(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama antes de on_turn_started quando a carga deste rato encheu.", "The game calls it before on_turn_started when this rat's load got full."}},
    {.name = "on_turn_started", .usage = "void on_turn_started(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama esta função uma vez por turno para cada rato. É aqui que o rato pede a sua ação. Nenhum programa roda sem ela.", "The game calls this function once a turn for each rat. Here the rat asks for its action. No program runs without it."}},
    {.name = "on_turn_ended", .usage = "void on_turn_ended(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama depois do turno, para cada rato. Serve para lembrar o que aconteceu: ações pedidas aqui não valem.", "The game calls it after the turn, for each rat. Good for remembering what happened: actions asked for here do not count."}},
    {.name = "on_colony_turn", .use = USE_COLONY, .usage = "void on_colony_turn(void) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama uma vez por turno, antes dos ratos, para a colônia inteira: recruit, research, craft, adopt e cast moram aqui.", "Battles only. The game calls it once a turn, before the rats, for the whole colony: recruit, research, craft, adopt and cast live here."}},
    {.name = "on_round_started", .use = USE_COLONY, .usage = "void on_round_started(int event) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama quando a rodada vira, antes de on_colony_turn. event diz o que mudou: COLD, JAMMING...", "Battles only. The game calls it when the round turns, before on_colony_turn. event tells what changed: COLD, JAMMING..."}},
    {.name = "on_craft", .use = USE_COLONY, .usage = "void on_craft(int *piece, int n) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama quando uma peça vai para a bancada, e entrega n partes fora de ordem. Deixe o vetor em ordem crescente e a peça sai fina.", "Battles only. The game calls it when a piece goes on the bench, and hands over n parts out of order. Leave the array in increasing order and the piece comes out fine."}},
    {.name = "on_task", .use = USE_RUN, .usage = "void on_task(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, enquanto a tarefa da rodada está aberta. Vem antes de tudo: o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, while the round's task is open. It comes before everything: a rat that acts here does not reach on_turn_started."}},
    {.name = "on_rat_lost", .use = USE_COLONY, .usage = "void on_rat_lost(int x, int y) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama antes de on_colony_turn quando um rato da colônia caiu em (x, y) no turno passado.", "Battles only. The game calls it before on_colony_turn when a rat of the colony fell at (x, y) in the last turn."}},
    {.name = "on_work_lost", .use = USE_COLONY, .usage = "void on_work_lost(int kind, int x, int y) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama antes de on_colony_turn quando uma obra da colônia foi derrubada: kind diz qual (FARM, TOWER...), e (x, y) onde ficava.", "Battles only. The game calls it before on_colony_turn when a work of the colony was pulled down: kind tells which (FARM, TOWER...), and (x, y) where it stood."}},
    {.name = "on_nest_hit", .use = USE_COLONY, .usage = "void on_nest_hit(int left) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama antes de on_colony_turn quando o ninho levou golpes no turno passado. left é a vida que sobrou.", "Battles only. The game calls it before on_colony_turn when the nest took blows in the last turn. left is the health it has now."}},
    {.name = "on_hungry", .use = USE_COLONY, .usage = "void on_hungry(int missing) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama antes de on_colony_turn quando não houve bytes para a manutenção e os ratos perderam vida. missing diz quantos faltaram.", "Battles only. The game calls it before on_colony_turn when there were not enough bytes for the upkeep and the rats lost health. missing tells how many were lacking."}},
    {.name = "on_enemy_spell", .use = USE_COLONY, .usage = "void on_enemy_spell(int spell) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama antes de on_colony_turn quando a rival lançou um feitiço: spell é FLOW, RUSH, SHIELD, SWEEP ou FORK.", "Battles only. The game calls it before on_colony_turn when the rival cast a spell: spell is FLOW, RUSH, SHIELD, SWEEP or FORK."}},
    {.name = "on_item", .usage = "int on_item(int item, int grade) {\n    $return 0;\n}", .tone = HL_API, .help = {"Só na batalha. O rato está em cima de um objeto, e o jogo pergunta a nota dele e a do que o rato veste. Fica a maior. Uma nota de 0 para baixo nunca é pega.", "Battles only. The rat stands on an object, and the game asks for its note and for that of what the rat wears. The higher stays. A note of 0 or less is never taken."}},
    {.name = "on_item_found", .use = USE_COLONY, .usage = "void on_item_found(int x, int y, int item) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama antes de on_colony_turn quando alguém vê um objeto novo em (x, y). item diz qual: BAG, LAMP, FLASK...", "Battles only. The game calls it before on_colony_turn when somebody sees a new object at (x, y). item tells which: BAG, LAMP, FLASK..."}},
    {.name = "on_trap_found", .use = USE_COLONY, .usage = "void on_trap_found(int x, int y, int trap) {\n    $\n}", .tone = HL_API, .help = {"Só na batalha. O jogo chama antes de on_colony_turn quando a colônia descobre uma armadilha em (x, y): chegando perto ou caindo nela. trap diz qual: SPIKE, GLUE...", "Battles only. The game calls it before on_colony_turn when the colony learns of a trap at (x, y): by coming near or by setting it off. trap tells which: SPIKE, GLUE..."}},
    {.name = "on_species", .use = USE_COLONY, .usage = "void on_species(int x, int y, int species) {\n    $\n}", .tone = HL_API, .help = {"Um inseto entrou na visão da colônia.", "An insect entered colony sight."}},
    {.name = "on_component", .use = USE_COLONY, .usage = "void on_component(int species, int total) {\n    $\n}", .tone = HL_API, .help = {"Chegou material biológico. total é o estoque desta espécie.", "New biological material. total is stock for this species."}},
    {.name = "on_spells", .use = USE_RUN, .usage = "void on_spells(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Feitiços. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Spells. It comes after on_task; a rat that acts here does not reach on_turn_started."}, .example = "if (formed(FLOW) && charge() >= spell_price(FLOW)) {\n    cast(FLOW);\n}", .inside = {"Chamado numa run, para cada rato, depois de on_task e só se a colônia pegou Feitiços. O rato que age aqui não chega a on_turn_started.", "Called in a run, for each rat, after on_task and only if the colony took Spells. A rat that acts here does not reach on_turn_started."}, .related = "cast, on_task, charge"},
    {.name = "on_monument", .use = USE_RUN, .usage = "void on_monument(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Monumento. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Monument. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_walls", .use = USE_RUN, .usage = "void on_walls(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Torres. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Towers. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_barracks", .use = USE_RUN, .usage = "void on_barracks(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Quartel. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Barracks. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_workshop", .use = USE_RUN, .usage = "void on_workshop(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Oficina. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Workshop. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_inns", .use = USE_RUN, .usage = "void on_inns(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Estalagens. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Inns. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_library", .use = USE_RUN, .usage = "void on_library(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Biblioteca. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Library. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_school", .use = USE_RUN, .usage = "void on_school(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Ofícios. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Trades. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_tunnels", .use = USE_RUN, .usage = "void on_tunnels(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Túneis. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Tunnels. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {.name = "on_atlas", .use = USE_RUN, .usage = "void on_atlas(void) {\n    $\n}", .tone = HL_API, .help = {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Atlas. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.", "The game calls it in a run, for each rat, if the colony took the module Atlas. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
};

#define WORD_COUNT ((int)(sizeof table / sizeof table[0]))

const ApiWord *api_words(int *count)
{
    *count = WORD_COUNT;
    return table;
}

const ApiWord *api_word(const char *word)
{
    for (int i = 0; i < WORD_COUNT; i++) {
        if (strcmp(table[i].name, word) == 0) {
            return &table[i];
        }
    }
    return NULL;
}

/* The editor wants only the three fields it uses; they point into the
 * table above and live as long as the program. */
const KnownWord *bot_words(int *count)
{
    static KnownWord words[WORD_COUNT];
    static bool ready;
    if (!ready) {
        for (int i = 0; i < WORD_COUNT; i++) {
            words[i] = (KnownWord){table[i].name, table[i].usage, table[i].tone};
        }
        ready = true;
    }
    *count = WORD_COUNT;
    return words;
}

bool api_words_complete(void)
{
    for (int i = 0; i < WORD_COUNT; i++) {
        const ApiWord *w = &table[i];
        if (w->name == NULL || w->name[0] == 0 || api_word(w->name) != w) {
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (strcmp(w->name, table[j].name) == 0) {
                return false;
            }
        }
        if (w->help_kind == HELP_STATIC) {
            if (w->help[LANG_PT] == NULL || w->help[LANG_EN] == NULL || w->help[LANG_PT][0] == 0 ||
                w->help[LANG_EN][0] == 0 || strcmp(w->help[LANG_PT], w->help[LANG_EN]) == 0) {
                return false;
            }
            continue;
        }
        if (w->help[LANG_PT] != NULL || w->help[LANG_EN] != NULL) {
            return false;
        }
        const int v = w->value;
        bool in_range = false;
        switch (w->help_kind) {
        case HELP_KIND: in_range = v > KIND_NONE && v < KIND_END; break;
        case HELP_ITEM: in_range = v > ITEM_NONE && v < ITEM_COUNT; break;
        case HELP_TRAP: in_range = v > TRAP_NONE && v < TRAP_COUNT; break;
        case HELP_VOCATION: in_range = v > VOCATION_NONE && v < VOCATION_COUNT; break;
        case HELP_ROUND: in_range = v >= ROUND_CALM && v < ROUND_KINDS; break;
        case HELP_SPELL: in_range = v > SPELL_NONE && v < SPELL_COUNT; break;
        case HELP_TECH: in_range = v >= TECH_MAP && v < TECH_COUNT; break;
        case HELP_STATIC: break;
        }
        if (!in_range) {
            return false;
        }
    }
    return true;
}
