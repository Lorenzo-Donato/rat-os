#include "core/tutorial.h"

#include <stddef.h>

static const TutorialStep steps[] = {
    {AT_DESK, TE_CONTINUE, TE_NEVER,
     {"Squeak! Alguém sentou na cadeira! Eu sou R-07, rato sênior deste terminal. O último operador saiu para buscar café em 1987. Vem, vou te mostrar a casa.",
      "Squeak! Somebody sat in the chair! I am R-07, senior rat of this terminal. The last operator went out for coffee in 1987. Come, I will show you around."},
     {"ENTER continua", "ENTER continues"},
     {NULL, NULL}},
    {AT_DESK, TE_CMD_HELP, TE_NEVER,
     {"Isto é um terminal: você digita, a máquina obedece. Às vezes ela até acerta.",
      "This is a terminal: you type, the machine obeys. Sometimes it even gets it right."},
     {"Digite ajuda e aperte ENTER", "Type help and press ENTER"},
     {NULL, NULL}},
    {AT_DESK, TE_CMD_CD, TE_NEVER,
     {"Os arquivos moram em pastas. A nossa se chama arena, e cd é como se entra numa pasta. Pode bater os pés antes.",
      "Files live in folders. Ours is called arena, and cd is how you walk into a folder. Wipe your feet first."},
     {"Digite cd arena", "Type cd arena"},
     {NULL, NULL}},
    {AT_DESK, TE_CMD_LS, TE_NEVER,
     {"Viu o prompt mudar para ~/arena? É assim que você sabe onde está. Agora olhe em volta: ls lista o que há na pasta.",
      "Did you see the prompt change to ~/arena? That is how you know where you are. Now look around: ls lists what is in the folder."},
     {"Digite ls", "Type ls"},
     {NULL, NULL}},
    {AT_DESK, TE_ENTER_STUDIO, TE_NEVER,
     {"bot.c é um programa em C, o cérebro dos ratos. Voltamos a ele já, já. Antes, a oficina onde se aprende a escrever código.",
      "bot.c is a C program, the brain of the rats. We will come back to it soon. First, the workshop where you learn to write code."},
     {"Digite estudio", "Type studio"},
     {NULL, NULL}},
    {AT_STUDIO, TE_RUN, TE_NEVER,
     {"Esta é a RatStudio: código à esquerda, missão à direita. O programa está errado de propósito. Rode assim mesmo: aqui, quebrar é de graça.",
      "This is RatStudio: code on the left, mission on the right. The program is wrong on purpose. Run it anyway: breaking things is free here."},
     {"Aperte F5 (ou Ctrl+5, se F5 mexer no brilho)", "Press F5 (or Ctrl+5, if F5 changes brightness)"},
     {NULL, NULL}},
    {AT_STUDIO, TE_PASS, TE_FAIL,
     {"Ele mostra o que esperava e o que recebeu. São 2 duplas de 2 ratos: na linha 5, troque o 0 por 2*2.",
      "It shows what it expected and what it got. It is 2 pairs of 2 rats: on line 5, change the 0 to 2*2."},
     {"Vá com as setas, edite e aperte F5", "Use the arrows, edit and press F5"},
     {"Quase! Leia a primeira linha do retorno, à direita. Sumiu um ponto e vírgula? O texto do printf mudou? Eu já roí um ponto e vírgula. Não recomendo.",
      "Almost! Read the first line of the feedback, on the right. Did a semicolon vanish? Did the printf text change? I once ate a semicolon. Not recommended."}},
    {AT_STUDIO, TE_MEMORY, TE_NEVER,
     {"SQUEAK! Funcionou! Sua fazenda já produz sozinha. Agora a parte que quase ninguém mostra: a memória por dentro.",
      "SQUEAK! It worked! Your farm now produces by itself. Now the part almost nobody shows you: the memory from the inside."},
     {"Aperte F7", "Press F7"},
     {NULL, NULL}},
    {AT_STUDIO, TE_STEP, TE_NEVER,
     {"Cada variável tem um endereço e um valor. Você pode andar pela execução, um passo de cada vez, e ver o 4 nascer.",
      "Each variable has an address and a value. You can walk through the run, one step at a time, and watch the 4 being born."},
     {"Aperte PgDn (ou Alt+→)", "Press PgDn (or Alt+→)"},
     {NULL, NULL}},
    {AT_STUDIO, TE_OPEN_MISSION, TE_NEVER,
     {"Terminou uma missão, F8 leva à próxima. Na que vem, o programa recebe dados: cada ler() entrega o próximo número.",
      "When a mission is done, F8 takes you to the next. In the coming one, the program receives data: each ler() hands over the next number."},
     {"Aperte F8", "Press F8"},
     {NULL, NULL}},
    {AT_STUDIO, TE_COMPLETE, TE_NEVER,
     {"O editor termina as palavras por você. Abra uma linha depois do 'int a' e escreva 'int b = le'. Aparece uma lista.",
      "The editor finishes words for you. Open a line after 'int a' and write 'int b = le'. A list appears."},
     {"Tab aceita a sugestão", "Tab accepts the suggestion"},
     {NULL, NULL}},
    {AT_STUDIO, TE_MOVE_LINE, TE_NEVER,
     {"Linha no lugar errado? Não reescreva: empurre. E Ctrl+Z desfaz qualquer trapalhada. Eu vivo de Ctrl+Z.",
      "A line in the wrong place? Do not retype it: push it. And Ctrl+Z undoes any mess. I live on Ctrl+Z."},
     {"Alt+↑ ou Alt+↓ empurra a linha", "Alt+↑ or Alt+↓ pushes the line"},
     {NULL, NULL}},
    {AT_STUDIO, TE_CAMPAIGN, TE_NEVER,
     {"Termine esta missão quando quiser: o código fica salvo. Veja o mapa do que vem por aí, e o RatBrain, que lembra onde você tropeça.",
      "Finish this mission whenever you like: the code is saved. See the map of what is coming, and RatBrain, which remembers where you stumble."},
     {"Aperte F6", "Press F6"},
     {NULL, NULL}},
    {AT_ANY, TE_ENTER_ARENA, TE_NEVER,
     {"É uma trilha só: aprende uma ideia na oficina, usa na Arena (as linhas âmbar). Lá o seu código comanda ratos de verdade. Bom, quase de verdade.",
      "It is a single trail: learn an idea in the workshop, use it in the Arena (the amber lines). There your code commands real rats. Well, almost real."},
     {"ESC até a mesa, e digite arena", "ESC to the desk, then type arena"},
     {NULL, NULL}},
    {AT_ARENA, TE_BY_HAND, TE_NEVER,
     {"Esse r1 sou eu, de capacete. Quero chegar na marca ><. Ensaie comigo: dirija com as setas e repare na chamada em C que cada tecla escreve.",
      "That r1 is me, with a helmet. I want to reach the mark ><. Rehearse with me: drive with the arrows and watch the C call each key writes."},
     {"Aperte E, depois a seta →", "Press E, then the → arrow"},
     {NULL, NULL}},
    {AT_ARENA, TE_WS_CODE, TE_NEVER,
     {"Viu? Andar é move(EAST). Só que na partida valendo ninguém dirige: quem manda é o programa. E ele me manda para a parede. Obrigado, programa.",
      "See? Walking is move(EAST). But in a match that counts nobody drives: the program commands. And it sends me into the wall. Thank you, program."},
     {"Aperte F2 para abrir o programa", "Press F2 to open the program"},
     {NULL, NULL}},
    {AT_ARENA, TE_FIELD_WON, TE_FIELD_LOST,
     {"Troque WEST por EAST. F7 compila e anda um turno: a linha que agiu acende no código enquanto eu ando no mapa. Vá apertando até a marca.",
      "Change WEST to EAST. F7 builds and plays a turn: the line that acted lights up in the code while I walk on the map. Keep pressing until the mark."},
     {"Corrija o código e aperte F7 até chegar", "Fix the code and press F7 until I arrive"},
     {"Acabou o tempo e eu conheci bem aquela parede. Confira se a linha diz move(EAST); e aperte F7 de novo: a partida recomeça.",
      "Time ran out, and I know that wall very well now. Check that the line says move(EAST); and press F7 again: the match starts over."}},
    {AT_ANY, TE_HANDBOOK, TE_NEVER,
     {"Última coisa, e a mais importante. Travou, em qualquer tela? O Manual do Operador tem teclas, comandos, C explicado e um plano para quando nada funciona.",
      "One last thing, the most important. Stuck, on any screen? The Operator's Handbook has keys, commands, C explained and a plan for when nothing works."},
     {"Aperte F9. Depois, ESC fecha", "Press F9. Then ESC closes it"},
     {NULL, NULL}},
    {AT_ANY, TE_CONTINUE, TE_NEVER,
     {"Pronto, o turno é seu. Siga a trilha com F8: oficina, Arena, oficina, Arena. Preso num campo? Ensaie com E. Se alguém aparecer com café, me acorde.",
      "Done, the shift is yours. Follow the trail with F8: workshop, Arena, workshop, Arena. Stuck on a field? Rehearse with E. If anyone shows up with coffee, wake me."},
     {"ENTER termina o tutorial", "ENTER ends the tutorial"},
     {NULL, NULL}},
};

int tutorial_count(void)
{
    return (int)(sizeof steps / sizeof steps[0]);
}

const TutorialStep *tutorial_step(const Tutorial *t)
{
    return t->step >= 0 && t->step < tutorial_count() ? &steps[t->step] : NULL;
}

bool tutorial_event(Tutorial *t, TutorialEvent e)
{
    const TutorialStep *s = tutorial_step(t);
    if (s == NULL) {
        return false;
    }
    if (e == s->done) {
        t->step++;
        t->oops = false;
        return true;
    }
    if (e == s->oops && !t->oops) {
        t->oops = true;
        return true;
    }
    return false;
}

bool tutorial_waits(const Tutorial *t)
{
    const TutorialStep *s = tutorial_step(t);
    return s != NULL && s->done == TE_CONTINUE;
}

TutorialBox tutorial_box(TutorialPlace where)
{
    switch (where) {
    case AT_STUDIO: return (TutorialBox){0, 18, 60, 9};  /* the empty end of the editor */
    case AT_ARENA: return (TutorialBox){29, 20, 71, 8};  /* the end of the events */
    default: return (TutorialBox){0, 22, 100, 7};        /* the corridor of the desk */
    }
}

int tutorial_floor(const Tutorial *t, TutorialPlace where, int bottom)
{
    return tutorial_step(t) != NULL ? tutorial_box(where).y : bottom;
}
