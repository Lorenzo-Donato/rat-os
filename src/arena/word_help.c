#include "arena/word_help.h"

#include <stdio.h>
#include <string.h>

#include "arena/run.h"
#include "core/i18n.h"

static const char *const kinds[KIND_END] = {
    "?", "STORE", "FARM", "TOWER", "BARRACKS", "LAB", "RADAR", "FENCE", "INN", "PIPE", "CLINIC", "KITCHEN", "WORKSHOP", "ARCHIVE",
    "MONUMENT", "WORKER", "SCOUT", "SOLDIER", "ENGINEER", "CARRIER", "MEDIC", "SLINGER", "MINER",
};
static const char *const items[ITEM_COUNT] = {"?", "BAG", "BLADE", "ARMOR", "BOOTS", "LAMP", "FAN", "FLASK", "NOTES"};
static const char *const traps[TRAP_COUNT] = {"?", "SPIKE", "GLUE", "THIEF", "STEAM", "NOISE", "ROT"};
static const char *const vocations[VOCATION_COUNT] = {"?", "FORESTERS", "MASONS", "TINKERS", "SCHOLARS", "RAIDERS"};
static const char *const rounds[ROUND_KINDS] = {"CALM", "CAVE_IN", "OPENING", "FEAST", "DROUGHT", "BLACKOUT", "JAMMING", "COLD", "SWARM", "SALE"};
static const char *const spells[SPELL_COUNT] = {"?", "FLOW", "RUSH", "SHIELD", "SWEEP", "FORK"};
static const char *const techs[TECH_COUNT] = {"CARTOGRAPHY", "BIG_CHEEKS", "SHARP_TEETH", "FAST_CLOCK"};

const char *kind_word(Kind k)
{
    return kinds[k > KIND_NONE && k < KIND_END ? k : KIND_NONE];
}

const char *item_word(Item item)
{
    return items[item > ITEM_NONE && item < ITEM_COUNT ? item : ITEM_NONE];
}

const char *trap_word(TrapKind kind)
{
    return traps[kind > TRAP_NONE && kind < TRAP_COUNT ? kind : TRAP_NONE];
}

/* --- functions, events and the plain constants ------------------------------------- */

static const struct {
    const char *word;
    const char *text[LANG_COUNT];
} entries[] = {
    {"species_at", {"Espécie visível, 0 sem inseto, -1 fora da visão.", "Visible species, 0 for no insect, -1 outside sight."}},
    {"opening", {"Plano aprendido do rival interno. 0 padrão, 1 defesa, 2 expansão. Para o jogador, 0.", "Built-in opening. 0 normal, 1 defense, 2 growth. Zero for the player."}},
    {"genes_at", {"Máscara de genes da colmeia. 0 sem genes, -1 fora da visão.", "Hive gene mask. Zero without traits, -1 outside sight."}},
    {"hive_at", {"Ninho visível de insetos, nível + 1. 0 sem ninho, -1 fora da visão.", "Visible hive level + 1. Zero for no hive, -1 outside sight."}},
    {"ally_kind", {"Classe do aliado visível, ou 0. Use com hand(dir).", "Visible ally class, or 0. Use with hand(dir)."}},
    {"ally_item", {"Peça do aliado visível ou 0.", "Visible ally equipment or 0."}},
    {"components", {"Componentes desta espécie no ninho, de 0 a 6.", "Components of this species in the nest, from 0 to 6."}},
    {"hybrid", {"Na oficina livre, use um componente da espécie e materiais. Ocupa o pedido de craft.", "In an idle workshop, spend one component and materials. Uses the craft order."}},
    {"recycle", {"Desmonte a peça mais simples do estoque na oficina. Uma peça fina ensina a fabricar mais rápido.", "Dismantle the lowest grade in stock. A fine sample teaches faster production."}},
    {"studied", {"1 se já desmontou uma peça fina desse tipo.", "1 if a fine sample of this type was dismantled."}},
    {"research_price", {"Preço atual da pesquisa em bytes.", "Current research cost in bytes."}},
    {"trap_wait", {"Turnos até poder armar de novo.", "Turns until another trap can be set."}},
    {"controlled", {"Setores exclusivos da colônia no último turno.", "Sectors exclusively held last turn."}},
    {"prosperity", {"Turnos consecutivos cumprindo a meta econômica.", "Consecutive turns meeting the economic goal."}},
    {"occupation", {"Turnos consecutivos dominando 5 dos 9 setores.", "Consecutive turns holding 5 of 9 sectors."}},
    {"SPIDER", {"Aranha, seda. Use components e hybrid.", "Spider, silk. Use components and hybrid."}},
    {"TERMITE", {"Cupim, mandíbula. Use components e hybrid.", "Termite, mandible. Use components and hybrid."}},
    {"BEETLE", {"Besouro, quitina. Use components e hybrid.", "Beetle, chitin. Use components and hybrid."}},
    {"ANT", {"Formiga, feromônio. Use components e hybrid.", "Ant, pheromone. Use components and hybrid."}},
    {"MOTH", {"Mariposa, antena. Use components e hybrid.", "Moth, antenna. Use components and hybrid."}},
    {"CORRUPTOR", {"Corruptor, núcleo. Use components e hybrid.", "Corruptor, core. Use components and hybrid."}},
    {"on_species", {"Um inseto entrou na visão da colônia.", "An insect entered colony sight."}},
    {"on_component", {"Chegou material biológico. total é o estoque desta espécie.", "New biological material. total is stock for this species."}},
    /* the game calls these */
    {"on_turn_started", {"O jogo chama esta função uma vez por turno para cada rato. É aqui que o rato pede a sua ação. Nenhum programa roda sem ela.",
                         "The game calls this function once a turn for each rat. Here the rat asks for its action. No program runs without it."}},
    {"on_turn_ended", {"O jogo chama depois do turno, para cada rato. Serve para lembrar o que aconteceu: ações pedidas aqui não valem.",
                       "The game calls it after the turn, for each rat. Good for remembering what happened: actions asked for here do not count."}},
    {"on_colony_turn", {"Só na batalha. O jogo chama uma vez por turno, antes dos ratos, para a colônia inteira: recruit, research, craft, adopt e cast moram aqui.",
                        "Battles only. The game calls it once a turn, before the rats, for the whole colony: recruit, research, craft, adopt and cast live here."}},
    {"on_round_started", {"Só na batalha. O jogo chama quando a rodada vira, antes de on_colony_turn. event diz o que mudou: COLD, JAMMING...",
                          "Battles only. The game calls it when the round turns, before on_colony_turn. event tells what changed: COLD, JAMMING..."}},
    {"on_craft", {"Só na batalha. O jogo chama quando uma peça vai para a bancada, e entrega n partes fora de ordem. Deixe o vetor em ordem crescente e a peça sai fina.",
                  "Battles only. The game calls it when a piece goes on the bench, and hands over n parts out of order. Leave the array in increasing order and the piece comes out fine."}},
    {"on_enemy_detected", {"O jogo chama antes de on_turn_started quando alguém viu um inimigo em (x, y). A primeira ação pedida no turno é a que vale.",
                           "The game calls it before on_turn_started when somebody saw an enemy at (x, y). The first action asked for in a turn is the one that counts."}},
    {"on_resource_depleted", {"O jogo chama antes de on_turn_started quando o depósito em (x, y) acabou: hora de esquecer esse lugar.",
                              "The game calls it before on_turn_started when the deposit at (x, y) ran out: time to forget that place."}},
    {"on_unit_damaged", {"O jogo chama antes de on_turn_started quando este rato levou dano. amount diz quanto.",
                         "The game calls it before on_turn_started when this rat was hurt. amount tells how much."}},
    {"on_route_blocked", {"O jogo chama antes de on_turn_started quando este rato não conseguiu andar na direção dir: parede, obra ou outro rato.",
                          "The game calls it before on_turn_started when this rat could not walk in direction dir: a wall, a work or another rat."}},
    {"on_inventory_full", {"O jogo chama antes de on_turn_started quando a carga deste rato encheu.",
                           "The game calls it before on_turn_started when this rat's load got full."}},
    {"on_task", {"O jogo chama numa run, para cada rato, enquanto a tarefa da rodada está aberta. Vem antes de tudo: o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, while the round's task is open. It comes before everything: a rat that acts here does not reach on_turn_started."}},
    {"on_item", {"Só na batalha. O rato está em cima de um objeto, e o jogo pergunta a nota dele e a do que o rato veste. Fica a maior. Uma nota de 0 para baixo nunca é pega.",
                 "Battles only. The rat stands on an object, and the game asks for its note and for that of what the rat wears. The higher stays. A note of 0 or less is never taken."}},
    {"on_item_found", {"Só na batalha. O jogo chama antes de on_colony_turn quando alguém vê um objeto novo em (x, y). item diz qual: BAG, LAMP, FLASK...",
                       "Battles only. The game calls it before on_colony_turn when somebody sees a new object at (x, y). item tells which: BAG, LAMP, FLASK..."}},
    {"on_trap_found", {"Só na batalha. O jogo chama antes de on_colony_turn quando a colônia descobre uma armadilha em (x, y): chegando perto ou caindo nela. trap diz qual: SPIKE, GLUE...",
                       "Battles only. The game calls it before on_colony_turn when the colony learns of a trap at (x, y): by coming near or by setting it off. trap tells which: SPIKE, GLUE..."}},
    {"on_rat_lost", {"Só na batalha. O jogo chama antes de on_colony_turn quando um rato da colônia caiu em (x, y) no turno passado.",
                     "Battles only. The game calls it before on_colony_turn when a rat of the colony fell at (x, y) in the last turn."}},
    {"on_work_lost", {"Só na batalha. O jogo chama antes de on_colony_turn quando uma obra da colônia foi derrubada: kind diz qual (FARM, TOWER...), e (x, y) onde ficava.",
                      "Battles only. The game calls it before on_colony_turn when a work of the colony was pulled down: kind tells which (FARM, TOWER...), and (x, y) where it stood."}},
    {"on_nest_hit", {"Só na batalha. O jogo chama antes de on_colony_turn quando o ninho levou golpes no turno passado. left é a vida que sobrou.",
                     "Battles only. The game calls it before on_colony_turn when the nest took blows in the last turn. left is the health it has now."}},
    {"on_hungry", {"Só na batalha. O jogo chama antes de on_colony_turn quando não houve bytes para a manutenção e os ratos perderam vida. missing diz quantos faltaram.",
                   "Battles only. The game calls it before on_colony_turn when there were not enough bytes for the upkeep and the rats lost health. missing tells how many were lacking."}},
    {"on_enemy_spell", {"Só na batalha. O jogo chama antes de on_colony_turn quando a rival lançou um feitiço: spell é FLOW, RUSH, SHIELD, SWEEP ou FORK.",
                        "Battles only. The game calls it before on_colony_turn when the rival cast a spell: spell is FLOW, RUSH, SHIELD, SWEEP or FORK."}},
    {"on_spells", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Feitiços. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Spells. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_monument", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Monumento. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Monument. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_walls", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Torres. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Towers. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_barracks", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Quartel. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Barracks. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_workshop", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Oficina. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Workshop. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_inns", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Estalagens. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Inns. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_library", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Biblioteca. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Library. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_school", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Ofícios. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Trades. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_tunnels", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Túneis. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Tunnels. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    {"on_atlas", {"O jogo chama numa run, para cada rato, se a colônia pegou o módulo Atlas. Vem depois de on_task; o rato que age aqui não chega a on_turn_started.",
     "The game calls it in a run, for each rat, if the colony took the module Atlas. It comes after on_task; a rat that acts here does not reach on_turn_started."}},
    /* the task of a run */
    {"marks", {"Quantas marcas a tarefa da rodada pôs no mapa para a sua colônia.",
     "How many marks the round's task put on the map for your colony."}},
    {"mark_x", {"A coluna da marca i, a partir da 0.",
     "The column of mark i, from 0."}},
    {"mark_y", {"A linha da marca i.",
     "The row of mark i."}},
    {"mark_value", {"O número da marca i. O que fazer com ele, só a regra da rodada diz, e ela não está aqui: leia e escreva.",
     "The number of mark i. Only the round's rule tells what to do with it, and it is not here: read it and write it."}},
    {"mark_done", {"1 se a marca i já foi apertada. Numa encomenda, quanto já foi levado até ela.",
     "1 if mark i was already pressed. In a supply, how much was taken to it."}},
    {"mark_taken", {"1 se há um rato da sua colônia em cima da marca i.",
     "1 if a rat of your colony stands on mark i."}},
    {"task_open", {"1 enquanto a sua colônia não resolveu a tarefa da rodada.",
     "1 while your colony has not solved the round's task."}},
    {"press", {"O rato aperta a marca em que está. Errado apaga as marcas e fere.",
     "The rat presses the mark it stands on. Wrong puts the marks out and hurts."}},
    {"toward", {"Só numa run: a direção do primeiro passo até (x, y), contornando paredes, se fica a até 20 passos. -1 se é longe ou não há caminho.",
     "Runs only: the direction of the first step to (x, y), around walls, if it is within 20 steps. -1 if it is far or there is no way."}},
    {"stay", {"O rato fica parado de propósito e descansa. Conta como a ação do turno: nada mais é chamado para ele.",
     "The rat stays put on purpose and rests. It counts as the turn's action: nothing else is called for it."}},
    /* about oneself */
    {"my_id", {"O número deste rato. Não muda nunca: serve para dividir tarefas.", "This rat's number. It never changes: good for splitting tasks."}},
    {"my_x", {"A coluna deste rato, a partir de 0 à esquerda.", "This rat's column, from 0 at the left."}},
    {"my_y", {"A linha deste rato, a partir de 0 em cima.", "This rat's row, from 0 at the top."}},
    {"my_hp", {"A vida deste rato.", "This rat's health."}},
    {"my_cargo", {"Quanto este rato carrega.", "How much this rat carries."}},
    {"cargo_max", {"Quanto este rato pode carregar. Uma mochila aumenta.", "How much this rat can carry. A bag adds to it."}},
    {"my_load", {"O que este rato carrega: BYTES, WOOD, STONE ou SCRAP. Um material por vez.", "What this rat carries: BYTES, WOOD, STONE or SCRAP. One material at a time."}},
    {"my_kind", {"A classe deste rato: WORKER, SCOUT...", "This rat's class: WORKER, SCOUT..."}},
    {"my_item", {"O que este rato veste, ou 0.", "What this rat wears, or 0."}},
    {"breath", {"O fôlego que sobra. Andar e trabalhar gastam; um turno parado devolve 4, ao lado de uma estalagem 12, e entregar no ninho, 10.",
                "Breath left. Walking and working spend it; a turn standing still gives 4 back, beside an inn 12, and delivering to the nest, 10."}},
    {"breath_max", {"O fôlego desta classe, cheio.", "This class's full breath."}},
    {"heat", {"A cabeça deste rato, de 0 a 100. Pensar muito esquenta; em 100 ele perde um turno.", "This rat's head, 0 to 100. Thinking hard heats it; at 100 it loses a turn."}},
    {"steps_left", {"Passos da RatVM que sobram neste turno.", "RatVM steps left this turn."}},
    {"recall", {"Lê a gaveta i deste rato, de 0 a 7. Começa em 0.", "Reads this rat's slot i, 0 to 7. It starts at 0."}},
    {"remember", {"Guarda um número na gaveta i deste rato, de 0 a 7, para os próximos turnos.", "Keeps a number in this rat's slot i, 0 to 7, for the next turns."}},
    /* the map */
    {"turn", {"O turno atual.", "The current turn."}},
    {"map_width", {"Quantas colunas o mapa tem.", "How many columns the map has."}},
    {"map_height", {"Quantas linhas o mapa tem.", "How many rows the map has."}},
    {"nest_x", {"A coluna do ninho desta colônia.", "The column of this colony's nest."}},
    {"nest_y", {"A linha do ninho desta colônia.", "The row of this colony's nest."}},
    {"look", {"O que há na célula, do que a colônia já viu: FLOOR, WALL, CRUMBS, GROVE, HEAP, NEST, BUILDING, UNKNOWN...",
              "What is on the cell, from what the colony has seen: FLOOR, WALL, CRUMBS, GROVE, HEAP, NEST, BUILDING, UNKNOWN..."}},
    {"crumbs", {"Quantos bytes sobram no depósito à vista em (x, y).", "How many bytes are left in the deposit in sight at (x, y)."}},
    {"left_at", {"Quanto sobra no depósito à vista em (x, y): migalhas, bosque ou monte. Um bosque vazio não cresce mais.",
                 "How much is left in the deposit in sight at (x, y): crumbs, grove or heap. An empty grove never grows back."}},
    {"unit_at", {"Quem está na célula à vista: NOBODY, ALLY ou ENEMY.", "Who is on the cell in sight: NOBODY, ALLY or ENEMY."}},
    {"nearest_x", {"A coluna do mais perto que a colônia conhece: CRUMBS, GROVE, HEAP, WALL, um tipo de obra... ou -1.",
                   "The column of the nearest one the colony knows: CRUMBS, GROVE, HEAP, WALL, a kind of work... or -1."}},
    {"nearest_y", {"A linha do mais perto que a colônia conhece, ou -1.", "The row of the nearest one the colony knows, or -1."}},
    {"enemy_x", {"A coluna do inimigo à vista mais perto, ou -1.", "The column of the nearest enemy in sight, or -1."}},
    {"enemy_y", {"A linha do inimigo à vista mais perto, ou -1.", "The row of the nearest enemy in sight, or -1."}},
    {"route", {"A direção do caminho mais curto até (x, y), ou -1. Exige CARTOGRAPHY, e cala na interferência.",
               "The direction of the shortest way to (x, y), or -1. Needs CARTOGRAPHY, and goes quiet in a jamming."}},
    {"aim", {"A direção em que um ataque acertaria um inimigo agora, ou -1. O atirador alcança 3 casas.",
             "The direction in which an attack would hit an enemy now, or -1. A slinger reaches 3 cells."}},
    {"building_at", {"O tipo da obra em (x, y); negativo se é do rival; 0 se não há.", "The kind of work at (x, y); negative if it is the rival's; 0 if none."}},
    {"work_left", {"Quanto falta para a obra em (x, y) ficar pronta.", "How much is left until the work at (x, y) is ready."}},
    {"piped", {"1 se o cano em (x, y) chega ao ninho ou a um armazém.", "1 if the pipe at (x, y) reaches the nest or a store."}},
    /* actions */
    {"move", {"Anda uma célula. Gasta 1 de fôlego, 2 com carga pesada.", "Walks one cell. Takes 1 breath, 2 with a heavy load."}},
    {"gather", {"Pega 1 do depósito ao lado: migalha, madeira ou sucata. Custa um turno e 1 de fôlego.",
                "Takes 1 from the deposit beside it: crumb, wood or scrap. Costs a turn and 1 breath."}},
    {"drop", {"Entrega tudo no ninho, num armazém ou num cano ligado.", "Delivers everything to the nest, a store or a connected pipe."}},
    {"attack", {"Morde quem está nessa direção. Custa 2 de fôlego.", "Bites whoever is in that direction. Costs 2 breath."}},
    {"dig", {"Cava a parede: ela vira chão e rende pedra. Também abre caminho para o rival. Custa 2 de fôlego por turno.",
             "Digs the wall: it becomes floor and gives stone. It also opens a way for the rival. Costs 2 breath a turn."}},
    {"build", {"Começa ou continua uma obra ao lado. O preço sai do ninho no começo; numa pronta, sobe o nível.",
               "Starts or goes on with a work beside it. The price leaves the nest at the start; on a finished one, raises its level."}},
    {"integrity", {"Vida da obra visível em %. 0 sem obra visível, acima de 100 com reforço.", "Visible structure health in %. 0 if unseen or absent, above 100 if reinforced."}},
    {"reinforce", {"Engenheiro em batalha livre: 1 pedra para blindar uma obra pronta e íntegra ao lado.", "Free battle engineer: spend 1 stone to brace an adjacent finished, intact structure."}},
    {"repair", {"Repara obra ou ninho (1 madeira em batalha livre), limpa corrupção ou, com médico, cura aliado.", "Mends a work or nest (1 wood in free battles), clears corruption or, for medics, heals allies."}},
    {"salvage", {"Desmonta uma obra sua ao lado. Metade do material volta; o resto se perde.", "Takes apart a work of yours beside it. Half of the material comes back; the rest is lost."}},
    {"equip", {"Veste uma peça do ninho, ao lado dele ou da oficina. Cada rato usa uma só, e trocar custa um turno.",
               "Puts on a piece from the nest, beside it or a workshop. Each rat wears only one, and changing costs a turn."}},
    {"train", {"Um operário aprende um ofício ao lado do ninho, por metade do preço da classe. Não tem volta.",
               "A worker learns a trade beside the nest, for half of the class's price. There is no way back."}},
    /* the colony */
    {"goal", {"Na Arena, quantos bytes o campo pede. Na batalha não há meta: devolve 0.", "In the Arena, how many bytes the field asks for. A battle has no goal: it returns 0."}},
    {"stored", {"Bytes no ninho. Parados, valem metade no fim.", "Bytes in the nest. Idle, they are worth half at the end."}},
    {"stock", {"Quanto há de BYTES, WOOD, STONE ou SCRAP no ninho.", "How much BYTES, WOOD, STONE or SCRAP is in the nest."}},
    {"price", {"Os bytes que o próximo desse tipo custa agora.", "The bytes the next one of that kind costs now."}},
    {"cost", {"Quanto de um material o próximo desse tipo custa agora: cost(FARM, WOOD).", "How much of a material the next one of that kind costs now: cost(FARM, WOOD)."}},
    {"affordable", {"1 se o ninho tem todos os materiais para o próximo desse tipo.", "1 if the nest has every material for the next one of that kind."}},
    {"count", {"Quantos desse tipo a colônia tem, prontos ou vivos.", "How many of that kind the colony has, finished or alive."}},
    {"population", {"Ratos vivos desta colônia.", "Living rats of this colony."}},
    {"population_max", {"Quantos ratos a colônia sustenta. Fazendas e estalagens aumentam.", "How many rats the colony feeds. Farms and inns add to it."}},
    {"recruit", {"Em on_colony_turn: pede um rato novo ao ninho. Mais ratos, mais manutenção a cada 20 turnos.",
                 "In on_colony_turn: asks the nest for a new rat. More rats, more upkeep every 20 turns."}},
    {"train_price", {"Quanto custa aprender o ofício dessa classe.", "What learning that class's trade costs."}},
    {"research", {"Em on_colony_turn, com um LAB pronto: aprende CARTOGRAPHY, BIG_CHEEKS, SHARP_TEETH ou FAST_CLOCK.",
                  "In on_colony_turn, with a finished LAB: learns CARTOGRAPHY, BIG_CHEEKS, SHARP_TEETH or FAST_CLOCK."}},
    {"knows", {"1 se a colônia já pesquisou isso.", "1 if the colony has researched that."}},
    {"nest_hp", {"A vida do ninho. Em 0, acabou.", "The nest's health. At 0 it is over."}},
    {"debt", {"Dívida de memória, em %: cada malloc sem free tira passos de todos.", "Memory debt, in %: every malloc without free takes steps from everyone."}},
    {"shared", {"Lê a posição i do mural da colônia, que todos os ratos veem.", "Reads place i of the colony's board, which every rat sees."}},
    {"share", {"Escreve na posição i do mural da colônia. As 256 primeiras são livres; as outras vêm de grab().",
               "Writes place i of the colony's board. The first 256 are free; the others come from grab()."}},
    {"grab", {"Como malloc, no mural: pede n inteiros do arquivo e responde onde começam, ou -1. Cada 32 em uso custam 1 byte de manutenção.",
              "Like malloc, on the board: asks for n integers of the archive and answers where they begin, or -1. Every 32 in use cost 1 byte of upkeep."}},
    {"release", {"Como free: devolve o pedaço do arquivo que começa em i.", "Like free: gives back the piece of the archive that begins at i."}},
    {"craft", {"Em on_colony_turn, com uma WORKSHOP pronta: põe uma peça na bancada. Uma por vez.", "In on_colony_turn, with a finished WORKSHOP: puts a piece on the bench. One at a time."}},
    {"crafting", {"A peça que está na bancada, ou 0.", "The piece on the bench, or 0."}},
    {"items", {"Quantas dessa peça esperam no ninho.", "How many of that piece wait in the nest."}},
    {"finds", {"Quantos objetos no chão a colônia conhece. Com i de 0 a finds() - 1, find_x(i) e as outras falam de cada um, do mais perto do ninho ao mais longe.",
               "How many things on the ground the colony knows of. With i from 0 to finds() - 1, find_x(i) and the others tell of each, from the nearest to the nest on."}},
    {"find_x", {"A coluna do objeto i.", "The column of object i."}},
    {"find_y", {"A linha do objeto i.", "The row of object i."}},
    {"find_item", {"O que é o objeto i: BAG, LAMP, FLASK...", "What object i is: BAG, LAMP, FLASK..."}},
    {"find_grade", {"O grau do objeto i, de 0, comum, a 3, o melhor.", "The grade of object i, from 0, plain, to 3, the best."}},
    {"my_grade", {"O grau do que este rato veste, de 0 a 3.", "The grade of what this rat wears, from 0 to 3."}},
    {"grade", {"O melhor grau dessa peça no ninho, de 0 a 3, ou -1 se não há nenhuma.", "The best grade of that item in the nest, from 0 to 3, or -1 if there is none."}},
    {"gives", {"Quanto uma peça dá nesse grau: gives(BLADE, 2) é o dano a mais. Cada peça mede uma coisa, e os números de duas peças não se comparam.",
               "How much an item gives at that grade: gives(BLADE, 2) is the extra damage. Each item measures one thing, and the numbers of two items do not compare."}},
    {"traps", {"Quantas armadilhas a colônia conhece. Com i de 0 a traps() - 1, trap_x(i), trap_y(i) e trap_kind(i) falam de cada uma, da mais perto do ninho à mais longe.",
               "How many traps the colony knows of. With i from 0 to traps() - 1, trap_x(i), trap_y(i) and trap_kind(i) tell of each, from the nearest to the nest on."}},
    {"trap_x", {"A coluna da armadilha i.", "The column of trap i."}},
    {"trap_y", {"A linha da armadilha i.", "The row of trap i."}},
    {"trap_kind", {"Qual é a armadilha i: SPIKE, GLUE, THIEF, STEAM, NOISE ou ROT. Negativo se é da colônia, e essas não pegam os nossos.",
                   "Which trap i is: SPIKE, GLUE, THIEF, STEAM, NOISE or ROT. Negative if it is the colony's, and those do not catch ours."}},
    {"trap_at", {"A armadilha que a colônia sabe que há em (x, y), negativa se é nossa, ou 0. Escondida, responde 0: só se descobre chegando perto. route() não desvia delas.",
                 "The trap the colony knows is at (x, y), negative if ours, or 0. A hidden one answers 0: one is found only by coming near. route() does not go around them."}},
    {"trap_cost", {"Quanta sucata custa armar uma desse tipo.", "How much scrap setting one of that kind costs."}},
    {"jammed", {"Turnos que faltam para os sentidos deste rato voltarem, depois de uma armadilha de ruído. Até lá ele vê só ao lado, e nearest_x e route respondem -1.",
                "Turns until this rat's senses come back, after a noise trap. Until then it sees only beside it, and nearest_x and route answer -1."}},
    {"disarm", {"Desarma uma armadilha conhecida ao lado e rende 1 de sucata. Engenheiro e minerador nunca erram; os outros, uma vez em três, disparam a armadilha em si mesmos.",
                "Disarms a known trap beside it and gives 1 scrap. Engineers and miners never fail; the others, one time in three, set it off on themselves."}},
    {"set_trap", {"Só na batalha: arma uma armadilha no chão vazio ao lado, paga com sucata do ninho. Ela não pega os nossos, e o rival só a vê chegando perto.",
                  "Battles only: sets a trap on the empty floor beside it, paid with scrap from the nest. It does not catch ours, and the rival sees it only by coming near."}},
    {"memory_slots", {"Quantos inteiros este rato guarda agora: 8, e mais com um caderno.", "How many integers this rat keeps now: 8, and more with a notebook."}},
    {"hand", {"Entrega o que veste ao ninho, à oficina ou a um dos nossos ao lado. O colega devolve o que vestia. Gasta o turno.",
              "Hands over what it wears to the nest, the workshop or one of ours beside it. The other gives back what it wore. Takes the turn."}},
    {"adopt", {"Em on_colony_turn, até o turno 15, uma vez só: escolhe a vocação da colônia.", "In on_colony_turn, until turn 15, only once: chooses the colony's vocation."}},
    {"vocation", {"A vocação escolhida, ou 0.", "The vocation chosen, or 0."}},
    {"monument_left", {"Turnos até o seu monumento vencer, ou -1.", "Turns until your monument wins, or -1."}},
    {"rival_monument", {"Turnos até o monumento rival vencer, ou -1. Se responder um número, é hora de ir derrubar.",
                        "Turns until the rival's monument wins, or -1. If it answers a number, it is time to go and bring it down."}},
    {"monument_x", {"A coluna do monumento rival pronto, ou -1.", "The column of the rival's finished monument, or -1."}},
    {"monument_y", {"A linha do monumento rival pronto, ou -1.", "The row of the rival's finished monument, or -1."}},
    /* rounds and spells */
    {"event", {"O evento desta rodada: CALM, COLD, JAMMING...", "This round's event: CALM, COLD, JAMMING..."}},
    {"next_event", {"O evento da próxima rodada, com um RADAR pronto; senão, -1.", "The next round's event, with a finished RADAR; otherwise, -1."}},
    {"round_left", {"Turnos até a rodada virar.", "Turns until the round turns."}},
    {"charge", {"A carga para feitiços. Programas que pensam pouco ganham mais.", "The charge for spells. Programs that think little earn more."}},
    {"cast", {"Em on_colony_turn: lança um feitiço, se os ratos estiverem no desenho e houver carga.", "In on_colony_turn: casts a spell, if rats stand in its pattern and there is charge."}},
    {"formed", {"1 se há ratos no desenho desse feitiço agora.", "1 if rats stand in that spell's pattern now."}},
    {"spell", {"O seu feitiço em vigor, ou 0.", "Your spell in force, or 0."}},
    {"rival_spell", {"O feitiço do rival em vigor, ou 0.", "The rival's spell in force, or 0."}},
    {"spell_price", {"Quanta carga o feitiço custa agora. Sobe 2 a cada uso.", "How much charge the spell costs now. It goes up 2 with each use."}},
    /* tiles */
    {"CRUMBS", {"Migalhas: gather() tira bytes. Acabam.", "Crumbs: gather() takes bytes. They run out."}},
    {"NORTH", {"A direção de cima: y diminui. Vale 0; as quatro vão de 0 a 3, e um for passa por todas.",
               "The way up: y goes down. It is 0; the four go from 0 to 3, and a for goes through them all."}},
    {"EAST", {"A direção da direita: x aumenta. Vale 1.", "The way right: x goes up. It is 1."}},
    {"SOUTH", {"A direção de baixo: y aumenta. Vale 2.", "The way down: y goes up. It is 2."}},
    {"WEST", {"A direção da esquerda: x diminui. Vale 3.", "The way left: x goes down. It is 3."}},
    {"UNKNOWN", {"O que look() responde de uma célula que a colônia nunca viu.", "What look() answers for a cell the colony never saw."}},
    {"FLOOR", {"Chão livre: dá para andar, se não houver outro rato ali.", "Open floor: one can walk there, if no other rat is on it."}},
    {"NEST", {"O ninho da sua colônia. Não se anda em cima: drop() entrega de uma célula ao lado.",
              "Your colony's nest. One cannot walk on it: drop() delivers from a cell beside it."}},
    {"RIVAL_NEST", {"O ninho do rival. Cai com 40 de dano, e aí a batalha acaba.", "The rival's nest. It falls after 40 damage, and then the battle ends."}},
    {"BUILDING", {"Uma obra, sua ou do rival. building_at() diz qual é e de quem.", "A work, yours or the rival's. building_at() tells which and whose."}},
    {"CORRUPT", {"Uma célula corrompida por um erro de memória. repair() conserta.", "A cell corrupted by a memory error. repair() mends it."}},
    {"NOBODY", {"O que unit_at() responde quando a célula à vista está vazia.", "What unit_at() answers when the cell in sight is empty."}},
    {"ALLY", {"O que unit_at() responde quando há um rato da sua colônia ali.", "What unit_at() answers when a rat of your colony is there."}},
    {"ENEMY", {"O que unit_at() responde quando há um rival ou um inseto ali.", "What unit_at() answers when a rival or a bug is there."}},
    {"MEMORY_SLOTS", {"Quantos inteiros cada rato guarda com remember(): 8, de 0 a 7. Um caderno achado dá mais: veja memory_slots().", "How many integers each rat keeps with remember(): 8, from 0 to 7. A notebook found gives more: see memory_slots()."}},
    {"GROVE", {"Bosque: gather() tira madeira. Cresce 1 a cada 12 turnos, se não for raspado até o fim.", "Grove: gather() takes wood. It grows 1 every 12 turns, unless it is emptied."}},
    {"HEAP", {"Monte de sucata: gather() tira sucata. Não volta.", "A heap of scrap: gather() takes scrap. It does not come back."}},
    {"WALL", {"Parede: dig() a derruba e rende pedra. As da borda não caem.", "Wall: dig() brings it down and gives stone. Those on the edge never fall."}},
    /* materials */
    {"BYTES", {"Bytes: de migalhas e fazendas. Pagam ratos, pesquisa, manutenção e parte das obras.", "Bytes: from crumbs and farms. They pay for rats, research, upkeep and part of the works."}},
    {"WOOD", {"Madeira: dos bosques. Fazendas, casas, mochilas e botas pedem.", "Wood: from groves. Farms, houses, bags and boots ask for it."}},
    {"STONE", {"Pedra: de paredes cavadas. Pesa o dobro. Torres, laboratório e armaduras pedem.", "Stone: from walls dug. It weighs double. Towers, the lab and armor ask for it."}},
    {"SCRAP", {"Sucata: de montes, de quem cai em combate e de obras desmontadas. Lâminas, lanternas e radares pedem.",
               "Scrap: from heaps, from whoever falls in a fight and from works taken apart. Blades, lamps and radars ask for it."}},
};

static bool entry_help(const char *word, char *out, size_t size)
{
    for (size_t i = 0; i < sizeof entries / sizeof entries[0]; i++) {
        if (strcmp(entries[i].word, word) == 0) {
            snprintf(out, size, "%s", entries[i].text[i18n_lang()]);
            return true;
        }
    }
    return false;
}

/* --- constants with numbers of their own ---------------------------------------------- */

static int index_of(const char *const *names, int count, const char *word)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(names[i], word) == 0) {
            return i;
        }
    }
    return -1;
}

/* "8 bytes, 4 madeira" */
static void price_text(const Price *p, char *out, size_t size)
{
    size_t n = 0;
    out[0] = 0;
    for (int m = 0; m < MAT_COUNT && n < size; m++) {
        if (p->of[m] > 0) {
            int wrote = snprintf(out + n, size - n, "%s%d %s", n > 0 ? ", " : "", p->of[m], material_name((Matter)m));
            n += wrote > 0 ? (size_t)wrote : 0;
        }
    }
}

static const char *work_text(Kind k)
{
    static const StrId texts[BUILD_END] = {
        [BUILD_STORE] = S_WK_STORE, [BUILD_FARM] = S_WK_FARM, [BUILD_TOWER] = S_WK_TOWER, [BUILD_BARRACKS] = S_WK_BARRACKS,
        [BUILD_LAB] = S_WK_LAB, [BUILD_RADAR] = S_WK_RADAR, [BUILD_FENCE] = S_WK_FENCE, [BUILD_INN] = S_WK_INN,
        [BUILD_PIPE] = S_WK_PIPE, [BUILD_CLINIC] = S_WK_CLINIC, [BUILD_KITCHEN] = S_WK_KITCHEN, [BUILD_WORKSHOP] = S_WK_WORKSHOP,
        [BUILD_ARCHIVE] = S_WK_ARCHIVE, [BUILD_MONUMENT] = S_WK_MONUMENT,
    };
    return tr(texts[k]);
}

static bool kind_help(const Arena *a, const char *word, char *out, size_t size)
{
    const int k = index_of(kinds, KIND_END, word);
    if (k <= KIND_NONE) {
        return false;
    }
    char price[96];
    const Price cost = arena_cost(a, SIDE_COLONY, (Kind)k);
    const KindFacts *f = kind_facts((Kind)k);
    price_text(&cost, price, sizeof price);
    if (kind_is_building((Kind)k)) {
        snprintf(out, size, "%s: %s. %s", kind_name((Kind)k), price, work_text((Kind)k));
    } else {
        snprintf(out, size, tr(S_WH_CLASS), kind_name((Kind)k), price, f->hp, f->cargo, f->attack, f->breath, f->vision, class_trait((Kind)k));
    }
    return true;
}

static bool item_help(const Arena *a, const char *word, char *out, size_t size)
{
    static const StrId texts[ITEM_COUNT] = {S_ITEM_NONE, S_WK_BAG, S_WK_BLADE, S_WK_ARMOR, S_WK_BOOTS, S_WK_LAMP, S_WK_FAN, S_WK_FLASK, S_WK_NOTES};
    const int i = index_of(items, ITEM_COUNT, word);
    if (i <= ITEM_NONE) {
        return false;
    }
    if (!item_made((Item)i)) {
        snprintf(out, size, tr(a->field.enabled && i == ITEM_NOTES ? S_WH_HYBRID : S_WH_FOUND), item_name((Item)i), tr(texts[i]));
        return true;
    }
    char price[96];
    const Price cost = arena_item_cost(a, SIDE_COLONY, (Item)i);
    price_text(&cost, price, sizeof price);
    snprintf(out, size, "%s: %s. %s", item_name((Item)i), price, tr(texts[i]));
    return true;
}

static bool trap_help(const char *word, char *out, size_t size)
{
    static const StrId texts[TRAP_COUNT] = {S_TRAP_NONE, S_WT_SPIKE, S_WT_GLUE, S_WT_THIEF, S_WT_STEAM, S_WT_NOISE, S_WT_ROT};
    const int i = index_of(traps, TRAP_COUNT, word);
    if (i <= TRAP_NONE) {
        return false;
    }
    snprintf(out, size, tr(S_WH_TRAP), trap_name((TrapKind)i), trap_cost((TrapKind)i), tr(texts[i]));
    return true;
}

static bool rule_help(const Arena *a, const char *word, char *out, size_t size)
{
    static const StrId learned[TECH_COUNT] = {S_WK_MAP, S_WK_CHEEKS, S_WK_TEETH, S_WK_CLOCK};
    const int v = index_of(vocations, VOCATION_COUNT, word);
    const int r = index_of(rounds, ROUND_KINDS, word);
    const int s = index_of(spells, SPELL_COUNT, word);
    const int t = index_of(techs, TECH_COUNT, word);
    if (v > VOCATION_NONE) {
        snprintf(out, size, "%s: %s.", vocation_name((Vocation)v), vocation_trait((Vocation)v));
    } else if (r >= 0) {
        snprintf(out, size, "%s: %s", round_name((RoundKind)r), round_advice((RoundKind)r));
    } else if (s > SPELL_NONE) {
        snprintf(out, size, tr(S_WH_SPELL), spell_name((Spell)s), spell_price(a, SIDE_COLONY, (Spell)s));
    } else if (t >= 0) {
        snprintf(out, size, tr(S_WH_TECH), tech_name((Tech)t), arena_research_cost(a, SIDE_COLONY, (Tech)t), tr(learned[t]));
    } else {
        return false;
    }
    return true;
}

bool word_help_basic(const char *word, char *out, size_t size)
{
    return entry_help(word, out, size);
}

bool word_help(const Arena *a, const char *word, char *out, size_t size)
{
    const bool known = entry_help(word, out, size) || kind_help(a, word, out, size) || item_help(a, word, out, size) || trap_help(word, out, size) ||
                       rule_help(a, word, out, size);
    const Module m = module_of_word(word);
    const size_t n = known ? strlen(out) : 0;
    if (known && !module_owned(a, SIDE_COLONY, m) && n < size) {
        snprintf(out + n, size - n, tr(S_RN_LOCKED_WORD), module_name(m));
    }
    return known;
}
