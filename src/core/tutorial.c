#include "core/tutorial.h"

#include <stddef.h>

static const TutorialStep steps[] = {
    {.place = AT_STUDIO, .done = TE_CONTINUE,
     .text = {"Squeak! Eu sou R-07, rato sênior deste terminal. Em cinco minutos você conhece a oficina e a Arena. É só um treino: nada daqui conta no seu jogo.",
              "Squeak! I am R-07, senior rat of this terminal. In five minutes you will know the workshop and the Arena. It is only practice: nothing here counts in your game."},
     .ask = {"ENTER continua   Ctrl+H me esconde", "ENTER continues   Ctrl+H hides me"}},
    {.place = AT_STUDIO, .done = TE_RUN,
     .text = {"Esta é a RatStudio: código à esquerda, missão à direita. O programa está errado de propósito. Rode assim mesmo: aqui, quebrar é de graça.",
              "This is RatStudio: code on the left, mission on the right. The program is wrong on purpose. Run it anyway: breaking things is free here."},
     .ask = {"Aperte F5 (ou Ctrl+5 no notebook)", "Press F5 (or Ctrl+5 on a laptop)"}},
    {.place = AT_STUDIO, .done = TE_PASS,
     .text = {"Ele mostra o que esperava e o que recebeu. São 2 duplas de 2 ratos: na linha 5, troque o 0 por 2*2.",
              "It shows what it expected and what it got. It is 2 pairs of 2 rats: on line 5, change the 0 to 2*2."},
     .ask = {"Vá com as setas, edite e aperte F5", "Use the arrows, edit and press F5"},
     .reactions = {
         {TE_FAIL_SYNTAX,
          {"O compilador não entendeu a linha com ✗. Quase sempre falta um ; no fim dela, ou da linha de cima. Eu já roí um ponto e vírgula. Não recomendo.",
           "The compiler did not understand the line with ✗. Almost always a ; is missing at its end, or on the line above. I once ate a semicolon. Not recommended."}},
         {TE_FAIL_OUTPUT,
          {"O programa roda, mas o número ainda não é 4. Quem decide é a linha 5: int ratos = 2 * 2; e o printf mostra o que estiver guardado.",
           "The program runs, but the number is not 4 yet. Line 5 decides: int rats = 2 * 2; and printf shows whatever is kept there."}},
         {TE_FAIL_FORMAT,
          {"O número está certo! Foi o texto do printf que mudou. Compare letra por letra à direita; Ctrl+Z desfaz até voltar.",
           "The number is right! It was the printf text that changed. Compare letter by letter on the right; Ctrl+Z undoes it."}},
         {TE_FAIL_OTHER,
          {"Quase! Leia o retorno à direita. Aqui a resposta precisa vir de uma variável, não digitada no texto. Ctrl+R traz o código inicial de volta.",
           "Almost! Read the feedback on the right. Here the answer must come from a variable, not typed in the text. Ctrl+R brings the first code back."}}},
     .reaction_count = 4},
    {.place = AT_STUDIO, .done = TE_EXPLAIN,
     .text = {"SQUEAK! Funcionou! À direita está o porquê. Antes de rodar, essa página explica a ideia; quando dá errado, faz a conta com você.",
              "SQUEAK! It worked! On the right is the reason. Before a run, that page explains the idea; when it goes wrong, it works the answer out with you."},
     .ask = {"Aperte Ctrl+E para fechar e abrir", "Press Ctrl+E to close and open it"}},
    {.place = AT_STUDIO, .done = TE_MEMORY,
     .text = {"Agora veja a memória por dentro. Compare o endereço e o valor de cada variável. Se você guardar dois dados no mesmo lugar, o segundo apaga o primeiro.",
              "Now look inside memory. Compare the address and value of each variable. If you store two values in the same place, the second replaces the first."},
     .ask = {"Aperte F7", "Press F7"}},
    {.place = AT_STUDIO, .done = TE_STEP,
     .text = {"Avance um passo e veja onde aparece o 4. Depois do tutorial, marque uma linha com Ctrl+B, rode F5 e use Ctrl+J para ir à próxima parada. Ctrl+R restaura o código inicial.",
              "Step forward and see where 4 appears. After the tutorial, mark a line with Ctrl+B, run F5 and use Ctrl+J to reach the next breakpoint. Ctrl+R resets the code."},
     .ask = {"Aperte PgDn (ou Alt+→)", "Press PgDn (or Alt+→)"}},
    {.place = AT_STUDIO, .done = TE_COMPLETE,
     .text = {"O editor escreve com você. Abra uma linha nova e digite prin: aparece uma lista. Errou? Ctrl+Z desfaz tudo. Eu vivo de Ctrl+Z.",
              "The editor writes with you. Open a new line and type prin: a list appears. A mistake? Ctrl+Z undoes everything. I live on Ctrl+Z."},
     .ask = {"Digite prin e aceite com Tab", "Type prin and accept with Tab"}},
    {.place = AT_ANY, .done = TE_ENTER_ARENA,
     .text = {"Isso é a oficina. No jogo, F8 leva à próxima etapa: ora outra missão, ora um campo da Arena, onde o seu código comanda ratos. Vamos ver um.",
              "That is the workshop. In the game, F8 takes you to the next stage: sometimes a mission, sometimes a field of the Arena, where your code commands rats. Let us see one."},
     .ask = {"Aperte F8 para ir à Arena", "Press F8 to go to the Arena"}},
    {.place = AT_ARENA, .done = TE_BY_HAND,
     .text = {"Esse r1 sou eu, de capacete. Quero chegar na marca ><. Ensaie comigo: dirija com as setas e repare na chamada em C que cada tecla escreve.",
              "That r1 is me, with a helmet. I want to reach the mark ><. Rehearse with me: drive with the arrows and watch the C call each key writes."},
     .ask = {"Aperte E, depois a seta →", "Press E, then the → arrow"}},
    {.place = AT_ARENA, .done = TE_WS_CODE,
     .text = {"Viu? Andar é move(EAST). Só que na partida valendo ninguém dirige: quem manda é o programa. E ele me manda para o lado errado.",
              "See? Walking is move(EAST). But in a match that counts nobody drives: the program commands. And it sends me the wrong way."},
     .ask = {"Aperte F2 para abrir o programa", "Press F2 to open the program"}},
    {.place = AT_ARENA, .done = TE_FIELD_WON,
     .text = {"Troque WEST por EAST. F7 compila e avança um turno. Cada rato faz uma ação por turno. A linha que agiu acende. Repita F7 até a marca.",
              "Change WEST to EAST. F7 builds and advances one turn. Each rat takes one action per turn. The line that acted lights up. Repeat F7 to the mark."},
     .ask = {"Corrija o código e aperte F7 até chegar", "Fix the code and press F7 until I arrive"},
     .reactions = {
         {TE_REFUSED,
          {"Ai! Não dá para andar para lá. O programa ainda pede WEST, e a marca fica a leste. Troque a direção dentro de move( ) e aperte F7.",
           "Ouch! There is no walking that way. The program still asks for WEST, and the mark is to the east. Change the direction inside move( ) and press F7."}},
         {TE_BUILD_FAIL,
          {"O programa não compilou, então eu fico parado. A linha com ✗ diz onde. Confira: move(EAST); com maiúsculas, parênteses e ponto e vírgula.",
           "The program did not build, so I stand still. The line with ✗ says where. Check: move(EAST); in capitals, with parentheses and a semicolon."}},
         {TE_FIELD_LOST,
          {"Acabou o tempo e eu não cheguei. Confira se a linha diz move(EAST); e aperte F7 de novo: a partida recomeça.",
           "Time ran out and I did not arrive. Check that the line says move(EAST); and press F7 again: the match starts over."}}},
     .reaction_count = 3},
    {.place = AT_ANY, .done = TE_HANDBOOK,
     .text = {"Abra o manual. Busque torre. No treino, repita D em F1 para ver mais dicas. Repare com madeira até 100%. Um engenheiro reforça com pedra. Se cair, reconstrua. H revê o resultado. ESC limpa a busca e ESC fecha.",
              "Open the handbook. Search for tower. In training, repeat D in F1 for more hints. Repair with wood to 100%. An engineer reinforces with stone. Rebuild fallen towers. H reviews the result. ESC clears search and ESC closes."},
     .ask = {"Aperte F9. Depois, ESC fecha", "Press F9. Then ESC closes it"}},
    {.place = AT_ANY, .done = TE_CONTINUE,
     .text = {"Pronto, você sabe o essencial. Na tela inicial, escolha Novo jogo. Lá a mesa é um terminal: digite estudio, e a trilha começa na primeira missão.\nNo terminal, digite ajuda. PgUp e PgDn, Alt+←/→ ou a roda percorrem a saída. Ctrl+End volta ao fim. ↑ e ↓ recuperam comandos.\nNo manual, digite para buscar e use ↑ e ↓ para trocar de página. No depurador, PgUp e PgDn percorrem a execução.\nPara repetir o treino, digite tutorial.",
              "Done, you know the essentials. On the title screen, choose New game. The desk there is a terminal: type studio, and the trail starts at the first mission.\nIn the terminal, type help. PgUp and PgDn, Alt+←/→ or the wheel scroll output. Ctrl+End returns to the latest. ↑ and ↓ recall commands.\nIn the handbook, type to search and use ↑ and ↓ to change pages. In the debugger, PgUp and PgDn walk through execution.\nTo practice again, type tutorial."},
     .ask = {"ENTER volta à tela inicial", "ENTER goes back to the title screen"}},
};

static const TutorialStep terminal_steps[] = {
    {.place = AT_DESK, .done = TE_CONTINUE,
     .text = {"Bem-vindo ao Terminal do RatOS! Não tenha medo da tela preta: ela é só um bate-papo direto com a máquina. Você digita um comando e aperta Enter.",
              "Welcome to the RatOS Terminal! Do not fear the black screen: it is just a direct chat with the machine. Type a command and press Enter."},
     .ask = {"ENTER continua   Ctrl+H esconde   Ctrl+Q sai", "ENTER continues   Ctrl+H hides   Ctrl+Q quits"}},
    {.place = AT_DESK, .done = TE_TERM_HELP,
     .text = {"Sempre que esquecer o que fazer, peça ajuda ao sistema! Digite ajuda e aperte Enter. Use PgUp/PgDn ou a roda do mouse se o texto for longo.",
              "Whenever you forget what to do, ask the system for help! Type help and press Enter. Use PgUp/PgDn or the mouse wheel if the text is long."},
     .ask = {"Digite ajuda (ou help) e aperte Enter", "Type help (or ajuda) and press Enter"}},
    {.place = AT_DESK, .done = TE_TERM_TAB,
     .text = {"Segredo de veterano: você NÃO precisa decorar nomes inteiros! Digite só as primeiras letras (como est ou hist) e aperte Tab para completar sozinho.",
              "Veteran secret: you do NOT need to memorize full names! Type just the first letters (like stu or sto) and press Tab to auto-complete."},
     .ask = {"Digite est (ou stu) e aperte Tab", "Type stu (or est) and press Tab"}},
    {.place = AT_DESK, .done = TE_TERM_CMD,
     .text = {"Boa! Outra dica: ↑ e ↓ repetem comandos antigos. Agora teste um comando útil: digite ls (ver arquivos) ou radio (ver a música tocando na RAT-FM).",
              "Nice! Another tip: ↑ and ↓ recall past commands. Now try a handy command: type ls (list files) or radio (see what is playing on RAT-FM)."},
     .ask = {"Digite ls ou radio e aperte Enter", "Type ls or radio and press Enter"}},
    {.place = AT_DESK, .done = TE_CONTINUE,
     .text = {"Você dominou o terminal! Daqui você abre tudo: estudio (aprender C), historia (campanha até BFS), pratica (Arena livre), guias (Academia) e F9 (Manual).",
              "You mastered the terminal! From here you open everything: studio (learn C), story (campaign to BFS), practice (free Arena), guides (Academy) and F9 (Handbook)."},
     .ask = {"ENTER termina o tour do terminal", "ENTER finishes the terminal tour"}},
};

static const TutorialStep arena_steps[] = {
    {.place = AT_ARENA, .done = TE_CONTINUE,
     .text = {"Esta é a Arena Livre! Aqui você treina seus ratos para batalhas no seu ritmo, sem depender do RatStudio. Quebrar código aqui custa zero!",
              "This is the Free Arena! Here you train your rats for battles at your own pace, independent of RatStudio. Breaking code here costs nothing!"},
     .ask = {"ENTER continua   Ctrl+Q sai do tour", "ENTER continues   Ctrl+Q exits tour"}},
    {.place = AT_ARENA, .done = TE_ARENA_PICKER,
     .text = {"Aperte P para abrir o Seletor de Prática. Lá você escolhe qualquer cenário de treino, o Modo História ou uma Batalha Livre na hora! Depois feche com ESC.",
              "Press P to open the Practice Picker. There you pick any training drill, Story Mode or a Free Battle right away! Then close it with ESC."},
     .ask = {"Aperte P para ver os treinos (ESC fecha)", "Press P to browse drills (ESC closes)"}},
    {.place = AT_ARENA, .done = TE_BY_HAND,
     .text = {"Antes de programar, experimente na mão! Aperte E para entrar no modo Ensaio e aperte qualquer seta: veja a chamada em C aparecer no log!",
              "Before coding, try by hand! Press E to enter Rehearsal mode and press any arrow key: watch the exact C call appear in the log!"},
     .ask = {"Aperte E, depois uma seta (E sai do ensaio)", "Press E, then an arrow (E leaves rehearsal)"}},
    {.place = AT_ARENA, .done = TE_WS_CODE,
     .text = {"Agora vamos abrir o cérebro do rato! F2 mostra o arquivo bot.c. A função on_turn_started() roda uma vez por turno para CADA rato seu.",
              "Now let us open the rat's brain! F2 shows bot.c. The on_turn_started() function runs once per turn for EACH of your rats."},
     .ask = {"Aperte F2 para ver o código do bot", "Press F2 to view the bot code"}},
    {.place = AT_ARENA, .done = TE_WS_DIAG,
     .text = {"Quando o rato não fizer o que você esperava, F3 (Diagnóstico) é seu melhor amigo: mostra cada passo, ações recusadas e o desperdício do bot!",
              "When a rat does not do what you expected, F3 (Diagnostics) is your best friend: it shows every step, refused actions and bot waste!"},
     .ask = {"Aperte F3 para abrir o Diagnóstico", "Press F3 to open Diagnostics"}},
    {.place = AT_ARENA, .done = TE_WS_DOCS,
     .text = {"Por fim, F4 abre o dicionário de comandos (move, gather, attack, look...). Para treinar contra rivais, volte a F1 e aperte B (Batalha Livre)!",
              "Finally, F4 opens the command dictionary (move, gather, attack, look...). To spar against rivals, go back to F1 and press B (Free Battle)!"},
     .ask = {"Aperte F4 para abrir a API (conclui o tour)", "Press F4 to open API docs (finishes tour)"}},
};

static const TutorialStep story_steps[] = {
    {.place = AT_STORY, .done = TE_CONTINUE,
     .text = {"Bem-vindo às Crônicas do Setor 7! São 10 capítulos em 3 Atos que levam você dos primeiros comandos até BFS completa e guerra de colônias!",
              "Welcome to Sector 7 Chronicles! 10 chapters across 3 Acts take you from your first commands all the way to full BFS and colony warfare!"},
     .ask = {"ENTER continua   Ctrl+Q sai do tour", "ENTER continues   Ctrl+Q exits tour"}},
    {.place = AT_STORY, .done = TE_STORY_SELECT,
     .text = {"Use ↑ e ↓ para explorar os capítulos à esquerda. À direita você lê a transmissão dos personagens, o objetivo, os comandos novos e uma dica tática.",
              "Use ↑ and ↓ to browse chapters on the left. On the right you read the character transmission, objective, new commands and a tactical tip."},
     .ask = {"Aperte ↓ ou ↑ para ver outro capítulo", "Press ↓ or ↑ to inspect another chapter"}},
    {.place = AT_STORY, .done = TE_CONTINUE,
     .text = {"Dentro do capítulo: D mostra dicas progressivas, F7 avança 1 turno, F3 explica erros e R restaura o código inicial. Quer pular? U libera todos!",
              "Inside a chapter: D shows progressive hints, F7 advances 1 turn, F3 explains errors and R resets starter code. Want to skip? U unlocks all!"},
     .ask = {"ENTER conclui (depois Enter joga o Cap. 1!)", "ENTER finishes (then Enter plays Ch. 1!)"}},
};

static const TutorialStep vision_steps[] = {
    {.place = AT_STUDIO, .done = TE_CONTINUE,
     .text = {"Bem-vindo ao Tour de RatVision e Pilha! Aqui vamos abrir o capô do computador para enxergar cada variável, quadro de pilha e endereço de memória ao vivo.",
              "Welcome to the RatVision & Stack Tour! Here we pop open the computer's hood to watch every variable, stack frame and memory address live."},
     .ask = {"ENTER continua   Ctrl+H esconde", "ENTER continues   Ctrl+H hides"}},
    {.place = AT_STUDIO, .done = TE_RUN,
     .text = {"Primeiro, rode o programa atual com F5 (ou Ctrl+Enter). Mesmo se o resultado ainda não passar na missão, o RatVM já grava a trilha completa da memória!",
              "First, run the current program with F5 (or Ctrl+Enter). Even if the output does not pass yet, RatVM records the full memory trace!"},
     .ask = {"Aperte F5 (ou Ctrl+Enter) para rodar", "Press F5 (or Ctrl+Enter) to run"}},
    {.place = AT_STUDIO, .done = TE_MEMORY,
     .text = {"Agora ligue a visão de Raio-X! Aperte F7 para abrir o Visualizador de Pilha e Memória à direita: veja os quadros de chamada (pilha), endereços e caixas vivas.",
              "Now switch on X-Ray vision! Press F7 to open the Stack & Memory Visualizer on the right: see call frames (stack), addresses and live boxes."},
     .ask = {"Aperte F7 para abrir Pilha & Memória", "Press F7 to open Stack & Memory"}},
    {.place = AT_STUDIO, .done = TE_STEP,
     .text = {"Use PgDn (ou Alt+→) para avançar passo a passo no tempo e PgUp (ou Alt+←) para voltar! Repare na linha acesa à esquerda e na variável mudando à direita.",
              "Use PgDn (or Alt+→) to step forward in time and PgUp (or Alt+←) to step back! Watch the glowing line on the left and the variable changing on the right."},
     .ask = {"Aperte PgDn (ou Alt+→) p/ avançar", "Press PgDn (or Alt+→) to step"}},
    {.place = AT_STUDIO, .done = TE_BREAKPOINT,
     .text = {"Último superpoder: ponto de parada! Aperte Ctrl+B na linha do cursor para marcar um ponto (●). Depois, Ctrl+J salta direto entre paradas na execução!",
              "Final superpower: breakpoints! Press Ctrl+B on the cursor line to mark a stop (●). Later, Ctrl+J jumps straight between breakpoints during replay!"},
     .ask = {"Aperte Ctrl+B p/ marcar parada (fim)", "Press Ctrl+B for breakpoint (finish)"}},
};

static const struct {
    const TutorialStep *steps;
    int count;
} tracks[TRACK_COUNT] = {
    [TRACK_CLASSIC]  = {steps, (int)(sizeof steps / sizeof steps[0])},
    [TRACK_TERMINAL] = {terminal_steps, (int)(sizeof terminal_steps / sizeof terminal_steps[0])},
    [TRACK_ARENA]    = {arena_steps, (int)(sizeof arena_steps / sizeof arena_steps[0])},
    [TRACK_STORY]    = {story_steps, (int)(sizeof story_steps / sizeof story_steps[0])},
    [TRACK_VISION]   = {vision_steps, (int)(sizeof vision_steps / sizeof vision_steps[0])},
};

int tutorial_count(void)
{
    return tracks[TRACK_CLASSIC].count;
}

int tutorial_track_count(TutorialTrack track)
{
    if (track < 0 || track >= TRACK_COUNT) {
        return 0;
    }
    return tracks[track].count;
}

void tutorial_start(Tutorial *t, int step)
{
    tutorial_start_track(t, TRACK_CLASSIC, step, false);
}

void tutorial_start_track(Tutorial *t, TutorialTrack track, int step, bool keep_save)
{
    int count = tutorial_track_count(track);
    *t = (Tutorial){
        .on = step >= 0 && step < count,
        .track = track,
        .keep_save = keep_save,
        .step = step,
    };
}

const TutorialStep *tutorial_step(const Tutorial *t)
{
    int count = tutorial_track_count(t->track);
    return t->on && t->step >= 0 && t->step < count ? &tracks[t->track].steps[t->step] : NULL;
}

const char *tutorial_text(const Tutorial *t, Lang lang)
{
    const TutorialStep *s = tutorial_step(t);
    if (s == NULL) {
        return "";
    }
    return t->reaction > 0 ? s->reactions[t->reaction - 1].text[lang] : s->text[lang];
}

bool tutorial_event(Tutorial *t, TutorialEvent e)
{
    const TutorialStep *s = tutorial_step(t);
    if (s == NULL) {
        return false;
    }
    if (e == s->done) {
        t->scroll = 0;
        t->step++;
        t->reaction = 0;
        t->on = t->step < tutorial_track_count(t->track);
        return true;
    }
    for (int i = 0; i < s->reaction_count; i++) {
        if (e == s->reactions[i].when && t->reaction != i + 1) {
            t->scroll = 0;
            t->reaction = i + 1;
            return true;
        }
    }
    return false;
}

bool tutorial_waits(const Tutorial *t)
{
    const TutorialStep *s = tutorial_step(t);
    return s != NULL && s->done == TE_CONTINUE;
}

TutorialBox tutorial_box(const Tutorial *t, TutorialPlace where, int cols, int rows)
{
    TutorialBox b;
    if (where == AT_ARENA) {
        b = (TutorialBox){cols - 71, rows - 10, 71, 8};
    } else if (where == AT_DESK) {
        b = (TutorialBox){0, rows - 8, cols, 7};
    } else if (where == AT_STORY) {
        int w = cols >= 100 ? 64 : cols - 2;
        b = (TutorialBox){cols - w, rows - 9, w, 8};
    } else {
        b = (TutorialBox){0, rows - 12, cols - 40, 9};
    }
    if (t->folded) {
        b.y += b.h - 1;
        b.h = 1;
    }
    return b;
}

int tutorial_floor(const Tutorial *t, TutorialPlace where, int bottom)
{
    if (tutorial_step(t) == NULL) return bottom;
    const int height = where == AT_ARENA ? 8 : where == AT_DESK ? 7 : where == AT_STORY ? 8 : 9;
    return bottom - (t->folded ? 1 : height);
}
