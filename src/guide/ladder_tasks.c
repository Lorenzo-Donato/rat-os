/* The ladder of hints: the tasks of a run, by the name of their kind. */
#include "guide/ladder_parts.h"

const LadderRow ladder_tasks[] = {
    {.id = "sequence",
     .concept = {"As marcas têm números, e a regra da rodada diz quais apertar e em que ordem. O número não muda durante a rodada.",
      "The marks have numbers, and the rule of the round tells which to press and in what order. The number does not change during the round."},
     .strategy = {"Separe dois trabalhos: escolher a próxima marca certa e levar um rato até ela.",
      "Split two jobs: choosing the next right mark and taking a rat to it."},
     .structure = {"Um int para a melhor candidata até agora. Ordenar todas é opcional.",
      "One int for the best candidate so far. Sorting them all is optional."},
     .steps = {"1. melhor = nenhuma\n"
      "2. para cada marca ainda não feita e que a regra aceita: se vem antes de melhor, melhor = ela\n"
      "3. ande até melhor; em cima dela, aperte",
      "1. best = none\n"
      "2. for each mark not done yet and accepted by the rule: if it comes before best, best = it\n"
      "3. walk to best; on top of it, press"},
     .partial = {"if (!mark_done(i) && (best < 0 || mark_value(i) < mark_value(best))) { best = i; }",
      "if (!mark_done(i) && (best < 0 || mark_value(i) < mark_value(best))) { best = i; }"}},
    {.id = "sieve",
     .concept = {"Uma peneira deixa passar só o que cumpre a regra. O resto da divisão (%) diz se um número é par, ímpar ou múltiplo de outro.",
      "A sieve lets through only what follows the rule. The remainder (%) tells whether a number is even, odd or a multiple of another."},
     .strategy = {"Escreva a regra como uma pergunta de sim ou não e use-a em cada marca.",
      "Write the rule as a yes or no question and use it on each mark."},
     .structure = {"Uma função que recebe o número e devolve 1 ou 0.",
      "A function that receives the number and returns 1 or 0."},
     .steps = {"1. serve(v): devolva se v cumpre a regra\n"
      "2. para cada marca não feita: se serve, vá até ela e aperte",
      "1. fits(v): return whether v follows the rule\n"
      "2. for each mark not done: if it fits, go to it and press"},
     .partial = {"if (mark_done(i) || mark_value(i) % 2 != 0) { continue; }",
      "if (mark_done(i) || mark_value(i) % 2 != 0) { continue; }"}},
    {.id = "vault",
     .concept = {"Todos os ratos leem o mesmo turn(). Quem combina a hora pelo turno não precisa trocar mensagens.",
      "All rats read the same turn(). Whoever agrees on the time by the turn need not exchange messages."},
     .strategy = {"Primeiro ponha um rato em cada marca. Só aperte quando nenhuma estiver vazia.",
      "First put a rat on each mark. Press only when none is empty."},
     .structure = {"claim(i) reserva a marca i para um rato. Um contador diz quantas têm alguém.",
      "claim(i) reserves mark i for a rat. A counter tells how many have someone."},
     .steps = {"1. cada rato reserva uma marca e vai até ela\n"
      "2. conte as marcas ocupadas\n"
      "3. se todas estão: aperte; senão: espere parado",
      "1. each rat reserves a mark and goes to it\n"
      "2. count the marks taken\n"
      "3. if all are: press; else: stand and wait"},
     .partial = {"for (int i = 0; i < marks(); i++) { if (!mark_taken(i)) { stay(); return; } }",
      "for (int i = 0; i < marks(); i++) { if (!mark_taken(i)) { stay(); return; } }"}},
    {.id = "clock",
     .concept = {"O resto de turn() pela medida vai de 0 até a medida menos 1 e recomeça, como os ponteiros de um relógio.",
      "The remainder of turn() by the measure goes from 0 to the measure minus 1 and starts again, like the hands of a clock."},
     .strategy = {"Chegue antes e espere em cima da marca pela hora certa.",
      "Arrive early and wait on top of the mark for the right moment."},
     .structure = {"Nenhuma: turn() e o operador % bastam.",
      "None: turn() and the operator % are enough."},
     .steps = {"1. vá até uma marca que serve\n"
      "2. em cima dela: se o resto do turno é o pedido, aperte; senão, espere",
      "1. go to a mark that fits\n"
      "2. on top of it: if the turn's remainder is the one asked for, press; else, wait"},
     .partial = {"if (turn() % 3 != 0) { stay(); return; }",
      "if (turn() % 3 != 0) { stay(); return; }"}},
    {.id = "supply",
     .concept = {"Cada marca pede uma quantidade de um material. press() solta a carga que o rato leva em cima dela.",
      "Each mark asks for an amount of a material. press() leaves the load the rat carries on top of it."},
     .strategy = {"Divida em duas viagens: buscar o material pedido e levá-lo à marca que ainda falta.",
      "Split it into two trips: fetching the material asked for and taking it to a mark still missing."},
     .structure = {"Nenhuma: my_load() diz o que o rato leva, e my_cargo(), quanto.",
      "None: my_load() tells what the rat carries, and my_cargo(), how much."},
     .steps = {"1. se leva o material certo: ande até uma marca não feita; em cima dela, aperte\n"
      "2. senão: colha desse material",
      "1. if carrying the right material: walk to a mark not done; on top of it, press\n"
      "2. else: gather that material"},
     .partial = {"if (my_cargo() > 0 && my_load() == WOOD) { walk_to(mark_x(i), mark_y(i)); return; }",
      "if (my_cargo() > 0 && my_load() == WOOD) { walk_to(mark_x(i), mark_y(i)); return; }"}},
    {.id = "rain",
     .concept = {"A regra diz onde as telhas caem em cada turno. Quem sabe calcular o turno seguinte sabe quais casas estarão seguras.",
      "The rule tells where tiles fall on each turn. Whoever can work out the next turn knows which cells will be safe."},
     .strategy = {"Pergunte se a sua casa será atingida. Se for, vá para uma vizinha que não será.",
      "Ask whether your cell will be hit. If so, go to a neighbor that will not."},
     .structure = {"Uma função perigo(x, y, t) e um contador para as quatro direções.",
      "A function danger(x, y, t) and a counter for the four directions."},
     .steps = {"1. se a minha casa é segura: fique\n"
      "2. senão, para cada direção livre: se a casa vizinha é segura, ande",
      "1. if my cell is safe: stay\n"
      "2. else, for each free direction: if the neighbor is safe, walk"},
     .partial = {"if (can_step(d) && !perigo(my_x() + dx(d), my_y() + dy(d), turn())) { move(d); return; }",
      "if (can_step(d) && !danger(my_x() + dx(d), my_y() + dy(d), turn())) { move(d); return; }"}},
    {.id = "pair",
     .concept = {"Para achar dois números com certa soma, a pergunta muda: dado o primeiro, qual tem de ser o segundo?",
      "To find two numbers with a certain sum, the question changes: given the first, what must the second be?"},
     .strategy = {"Com poucas marcas, teste todos os pares. Depois mande um rato a cada uma e aperte junto.",
      "With few marks, test every pair. Then send a rat to each and press together."},
     .structure = {"Dois contadores, i e j, com j sempre maior que i. Uma tabela é opcional.",
      "Two counters, i and j, with j always larger than i. A table is optional."},
     .steps = {"1. para cada marca i: para cada marca j depois de i: se os números somam o pedido, guarde o par\n"
      "2. um rato em cada uma; aperte quando as duas estiverem ocupadas",
      "1. for each mark i: for each mark j after i: if the numbers add up to the target, keep the pair\n"
      "2. one rat on each; press when both are taken"},
     .partial = {"if (mark_value(i) + mark_value(j) == soma) { a = i; b = j; }",
      "if (mark_value(i) + mark_value(j) == sum) { a = i; b = j; }"}},
    {.id = "watch",
     .concept = {"A contagem só avança enquanto há alguém em cima da marca. Sair, mesmo por um turno, recomeça do zero.",
      "The count only moves while someone is on top of the mark. Leaving, even for one turn, starts from zero."},
     .strategy = {"Reserve ratos só para isto e deixe os outros com a colheita.",
      "Set some rats aside only for this and leave the others gathering."},
     .structure = {"claim(i) dá a cada marca um dono fixo.",
      "claim(i) gives each mark a fixed owner."},
     .steps = {"1. reserve uma marca\n"
      "2. se ainda não está nela: ande\n"
      "3. se já está: fique parado até o fim da rodada",
      "1. reserve a mark\n"
      "2. if not on it yet: walk\n"
      "3. if already there: stand still until the end of the round"},
     .partial = {"if (on_mark(i)) { stay(); return; }",
      "if (on_mark(i)) { stay(); return; }"}},
    {.id = "module",
     .concept = {"A prova pede que você use, no turno certo, a palavra que acabou de pegar. Usar em outro turno zera a conta.",
      "The test asks you to use, on the right turn, the word you have just taken. Using it on another turn takes the count to zero."},
     .strategy = {"Leia em tarefa.c o que conta como usar. Um rato só, com a hora marcada, já cumpre a tarefa.",
      "Read in tarefa.c what counts as using it. A single rat, with the time set, already does the task."},
     .structure = {"Nenhuma: claim(i) escolhe o rato, e o resto de turn() escolhe a hora.",
      "None: claim(i) chooses the rat, and the remainder of turn() chooses the time."},
     .steps = {"1. se sou o rato escolhido e a tarefa está aberta:\n"
      "2. se o resto do turno é o pedido: use a palavra\n"
      "3. senão: espere",
      "1. if I am the chosen rat and the task is open:\n"
      "2. if the turn's remainder is the one asked for: use the word\n"
      "3. else: wait"},
     .partial = {"if (task_open() && claim(0) && turn() % 4 != 0) { stay(); return; }",
      "if (task_open() && claim(0) && turn() % 4 != 0) { stay(); return; }"}},
};
const int ladder_tasks_count = (int)(sizeof ladder_tasks / sizeof ladder_tasks[0]);
