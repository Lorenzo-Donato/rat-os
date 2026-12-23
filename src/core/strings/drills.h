#ifndef RATOS_STRINGS_DRILLS_H
#define RATOS_STRINGS_DRILLS_H

/* The strings of the API training. Included by core/i18n.h only. */
#define RATOS_STRINGS_DRILLS(X) \
    X(S_HELP_TREINO_API, "  treino-api pratique cada função da API dos ratos", \
                         "  treino-api practice every function of the rats' API") \
    X(S_DR_TITLE, "TREINO DA API", "API TRAINING") \
    X(S_DR_COUNT, "%d/%d exercícios resolvidos", "%d/%d exercises solved") \
    X(S_DR_LIST, "EXERCÍCIOS", "EXERCISES") \
    X(S_DR_TASK, "TAREFA", "TASK") \
    X(S_DR_WORDS, "O QUE VOCÊ TREINA", "WHAT YOU PRACTICE") \
    X(S_DR_HINT, "DICA", "HINT") \
    X(S_DR_ANSWER, "UMA RESPOSTA POSSÍVEL", "ONE POSSIBLE ANSWER") \
    X(S_DR_FACTS, "VALORES AGORA (rato r%d)", "VALUES NOW (rat r%d)") \
    X(S_DR_SITUATION, "SITUAÇÃO %d/%d: ANTES DO TURNO", "SITUATION %d/%d: BEFORE THE TURN") \
    X(S_DR_AFTER, "SITUAÇÃO %d/%d: DEPOIS DO SEU TURNO", "SITUATION %d/%d: AFTER YOUR TURN") \
    X(S_DR_PRINTED, "O QUE O printf ESCREVEU", "WHAT printf WROTE") \
    X(S_DR_BOARD, "MURAL DEPOIS DO TURNO", "BOARD AFTER THE TURN") \
    X(S_DR_MEMORY, "MEMÓRIA DO RATO r%d", "MEMORY OF RAT r%d") \
    X(S_DR_EVENTS, "O QUE ACONTECEU", "WHAT HAPPENED") \
    X(S_DR_NO_EVENTS, "Nada que se visse.", "Nothing to be seen.") \
    X(S_DR_L_RAT, "seu rato", "your rat") \
    X(S_DR_L_RIVAL, "rival", "rival") \
    X(S_DR_L_NEST, "ninho", "nest") \
    X(S_DR_L_CRUMBS, "migalhas", "crumbs") \
    X(S_DR_L_ITEM, "objeto", "item") \
    X(S_DR_L_TRAP, "armadilha", "trap") \
    X(S_DR_LIST_HELP, "↑↓ escolher  PgUp/PgDn grupo  Enter praticar  N próximo por fazer  Esc voltar", \
                      "↑↓ choose  PgUp/PgDn group  Enter practice  N next to do  Esc back") \
    X(S_DR_HELP, "F5 conferir PgUp/PgDn situação F7 antes/depois F6 dica F8 próximo ^R recomeçar Esc lista", \
                 "F5 check PgUp/PgDn situation F7 before/after F6 hint F8 next ^R start over Esc list") \
    X(S_DR_READY, "Leia a tarefa, escreva o programa e aperte F5 para conferir. Shift+PgDn rola o texto ao lado.", \
                  "Read the task, write the program and press F5 to check it. Shift+PgDn scrolls the text beside it.") \
    X(S_DR_PASSED, "● Certo nas %d situações! F8 vai para o próximo.", \
                   "● Right in all %d situations! F8 goes to the next one.") \
    X(S_DR_ALL_DONE, "● Certo! E não falta nenhum: você praticou a API inteira.", \
                     "● Right! And none is left: you practiced the whole API.") \
    X(S_DR_NOT_SAVED, "● Certo, mas o progresso não pôde ser gravado.", "● Right, but the progress could not be written.") \
    X(S_DR_BROKEN, "✗ Não compila. %s", "✗ It does not build. %s") \
    X(S_DR_CRASHED, "✗ Situação %d: o programa parou. %s", "✗ Situation %d: the program stopped. %s") \
    X(S_DR_WRONG, "✗ Situação %d: %s", "✗ Situation %d: %s") \
    X(S_DR_UNUSED, "✗ O resultado está certo, mas este exercício treina %s: use-a no programa.", \
                   "✗ The result is right, but this exercise practices %s: use it in the program.") \
    X(S_DR_HINT_SHOWN, "A dica está no painel. F6 de novo mostra uma resposta.", \
                       "The hint is on the panel. F6 again shows an answer.") \
    X(S_DR_ANSWER_SHOWN, "A resposta está no painel. Seu código não mudou.", \
                         "The answer is on the panel. Your code did not change.") \
    X(S_DR_RESET, "O programa voltou ao começo. ^Z desfaz.", "The program is back to the start. ^Z undoes it.") \
    X(S_DR_NO_AFTER, "Para ver depois do turno, o programa precisa compilar.", \
                     "To see after the turn, the program has to build.") \
    X(S_DR_WHY_INTENT, "o rato r%d pediu %s; o esperado era %s.", "rat r%d asked for %s; expected %s.") \
    X(S_DR_WHY_ITEM, "sobre o objeto no chão, o rato r%d decidiu %s; o esperado era %s.", \
                     "about the item on the floor, rat r%d decided to %s; expected to %s.") \
    X(S_DR_TAKE, "trocar", "take it") \
    X(S_DR_LEAVE, "deixar", "leave it") \
    X(S_DR_WHY_ORDER, "a colônia pediu %s; o esperado era %s.", "the colony ordered %s; expected %s.") \
    X(S_DR_WHY_SORTED, "as peças não ficaram em ordem crescente.", "the pieces did not end up in increasing order.") \
    X(S_DR_WHY_BOARD, "a posição %d do mural ficou com %d; o esperado era %d.", \
                      "place %d of the board was left with %d; expected %d.") \
    X(S_DR_WHY_MEMORY, "a gaveta %d do rato r%d ficou com %d; o esperado era %d.", \
                       "slot %d of rat r%d was left with %d; expected %d.") \
    X(S_DR_WHY_ARCHIVE, "o arquivo ficou com %d inteiros em uso; o esperado era %d.", \
                        "the archive was left with %d integers in use; expected %d.") \
    X(S_DR_NOTHING, "nada", "nothing") \
    X(S_DR_G_RAT, "Quem sou eu", "Who am I") \
    X(S_DR_G_EYES, "O que está em volta", "What is around") \
    X(S_DR_G_HANDS, "Carga, fôlego e cabeça", "Cargo, breath and head") \
    X(S_DR_G_NEST, "Ninho, estoque e preços", "Nest, stock and prices") \
    X(S_DR_G_MEMORY, "Memória e mural", "Memory and board") \
    X(S_DR_G_WORKS, "Obras", "Works") \
    X(S_DR_G_COLONY, "Ordens da colônia", "Colony orders") \
    X(S_DR_G_ITEMS, "Oficina e objetos", "Workshop and items") \
    X(S_DR_G_TRAPS, "Armadilhas", "Traps") \
    X(S_DR_G_ROUNDS, "Rodadas, feitiços, monumentos", "Rounds, spells, monuments") \
    X(S_DR_G_FIELD, "Insetos, aliados e vitória", "Insects, allies and winning") \
    X(S_DR_G_TASKS, "Tarefas de uma run", "Tasks of a run") \
    X(S_DR_G_NEWS, "Eventos: o jogo chama você", "Events: the game calls you") \
    X(S_DR_G_MODULES, "Módulos de uma run", "Modules of a run")

#endif
