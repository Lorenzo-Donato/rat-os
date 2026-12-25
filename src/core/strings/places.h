#ifndef RATOS_STRINGS_PLACES_H
#define RATOS_STRINGS_PLACES_H

/* The strings of the worktree, the radio, the profile, the Academy and the Catalog. Included by core/i18n.h only. */
#define RATOS_STRINGS_PLACES(X) \
    X(S_WT_BAD_PATH, "caminho inválido: use letras, números, . _ - e no máximo 4 pastas, dentro do projeto", \
                     "invalid path: use letters, digits, . _ - and at most 4 folders, inside the project") \
    X(S_WT_EXISTS, "já existe", "already exists") \
    X(S_WT_NOT_FOUND, "não existe", "does not exist") \
    X(S_WT_NO_PARENT, "a pasta de destino não existe (crie com mkdir)", "the target folder does not exist (create it with mkdir)") \
    X(S_WT_NOT_DIR, "não é uma pasta", "is not a folder") \
    X(S_WT_IS_DIR, "é uma pasta", "is a folder") \
    X(S_WT_NOT_EMPTY, "a pasta não está vazia (use rm -r)", "the folder is not empty (use rm -r)") \
    X(S_WT_FULL, "o projeto está cheio (64 itens ou 128 KiB)", "the project is full (64 items or 128 KiB)") \
    X(S_WT_TOO_BIG, "arquivo grande demais (16 KiB)", "file too big (16 KiB)") \
    X(S_WT_INTO_ITSELF, "uma pasta não cabe dentro dela mesma", "a folder cannot go inside itself") \
    X(S_AR_WIN_UNITS, "RATOS", "RATS") \
    X(S_AR_WIN_DETAIL, "RATO %d · ÚLTIMO TURNO", "RAT %d · LAST TURN") \
    X(S_AR_WIN_MATCH, "PARTIDA · ANTES E DEPOIS", "MATCH · BEFORE AND AFTER") \
    X(S_AR_WIN_HISTORY, "TURNOS", "TURNS") \
    X(S_AR_D_CALLED, "Chamadas: %s", "Calls: %s") \
    X(S_AR_D_STEPS, "Passos: %d de %d", "Steps: %d of %d") \
    X(S_AR_D_IGNORED, "Ações ignoradas: %d (a primeira na linha %d): um rato faz uma ação por turno", \
                      "Ignored actions: %d (the first at line %d): a rat does one action per turn") \
    X(S_AR_D_INTENT, "Intenção: %s (%s)", "Intent: %s (%s)") \
    X(S_AR_D_SEEN, "Nessa hora: %s", "At that moment: %s") \
    X(S_AR_D_STEP, "Passo a passo: %d de %d  (PgUp e PgDn andam)", "Step by step: %d of %d  (PgUp and PgDn walk)") \
    X(S_AR_D_STEP_MORE, "Passo a passo: %d de %d  (PgUp e PgDn; o turno teve %d)", "Step by step: %d of %d  (PgUp and PgDn; the turn had %d)") \
    X(S_AR_D_NO_STEP, "Passo a passo: jogue um turno (F7) e ande por ele com PgUp e PgDn.", \
                      "Step by step: play a turn (F7) and walk through it with PgUp and PgDn.") \
    X(S_AR_D_WATCH, "Vigia: %s = %s  (W troca, N vai à próxima mudança)", "Watch: %s = %s  (W cycles, N goes to the next change)") \
    X(S_AR_D_WATCH_HINT, "W marca uma variável do passo para vigiar.", "W marks a variable of the step to watch.") \
    X(S_AR_D_NO_INTENT, "Intenção: nenhuma: o rato ficou parado", "Intent: none: the rat stood still") \
    X(S_AR_D_OUTPUT, "printf:", "printf:") \
    X(S_AR_D_MEMORY, "Memória (recall 0-7):", "Memory (recall 0-7):") \
    X(S_AR_D_BOARD, "Mural (compartilhado): %d em uso", "Board (shared): %d in use") \
    X(S_AR_D_BOARD_MORE, "+%d", "+%d") \
    X(S_AR_D_TOTALS, "Pegou %d · entregou %d · recusas %d · bloqueios %d · dano %d", \
                     "Took %d · delivered %d · refused %d · blocked %d · damage %d") \
    X(S_AR_D_TABLE, "            build  turno  bytes   passos  recusas", \
                    "            build   turn  bytes    steps  refused") \
    X(S_AR_D_THIS, "esta", "this") \
    X(S_AR_D_BEFORE, "anterior", "previous") \
    X(S_AR_D_NO_BEFORE, "Sem partida anterior. Mude o código, F5 e Shift+R para comparar.", \
                        "No previous match. Change the code, F5 and Shift+R to compare.") \
    X(S_AR_D_HIST_HEAD, "turno bytes eventos passos sinais", "turn  bytes events  steps  signals") \
    X(S_AR_D_LEGEND, "m mordida i inseto r recusa X erro d esgotou b entrega F fim", \
                     "m bite i bug r refused X error d dry b delivery F end") \
    X(S_AR_WIN_DOCS, "DOCUMENTAÇÃO", "DOCUMENTATION") \
    X(S_AR_ERR, "erro", "error") \
    X(S_AR_ERR_AT, "erro l.%d", "error l.%d") \
    X(S_OPT_MUSIC_MODE, "Modo da rádio (RAT-FM)", "Radio mode (RAT-FM)") \
    X(S_OPT_MUSIC_INTENSITY, "Intensidade musical", "Music intensity") \
    X(S_OPT_INT_LOW, "suave", "soft") \
    X(S_OPT_INT_NORM, "normal", "normal") \
    X(S_OPT_INT_HIGH, "intensa", "vivid") \
    X(S_HELP_STORY, "  historia modo história: batalhas progressivas até BFS", \
                    "  story    story mode: progressive battles up to BFS") \
    X(S_HELP_PRATICA, "  pratica  arena livre para treinar e testar bots", \
                      "  practice free arena sandbox to train and test bots") \
    X(S_HELP_RADIO, "  radio    controla a RAT-FM (next, prev, mode)", \
                    "  radio    controls RAT-FM (next, prev, mode)") \
    X(S_RADIO_USAGE, "Use: radio | radio next | radio prev | radio list | radio play <0-9> | radio mode adaptive|focus|ambient|jungle", \
                     "Use: radio | radio next | radio prev | radio list | radio play <0-9> | radio mode adaptive|focus|ambient|jungle") \
    X(S_RADIO_NOW, "RAT-FM: %s · modo: %s · fase: %s (Alt+N prox, Alt+P ant, Alt+M modo)", \
                   "RAT-FM: %s · mode: %s · phase: %s (Alt+N next, Alt+P prev, Alt+M mode)") \
    X(S_RADIO_MODE_SET, "RAT-FM modo: %s", "RAT-FM mode: %s") \
    X(S_ST_TITLE, "MODO HISTÓRIA · CRÔNICAS DO SETOR 7", "STORY MODE · SECTOR 7 CHRONICLES") \
    X(S_ST_BRIEFING, "TRANSMISSÃO", "TRANSMISSION") \
    X(S_ST_OBJECTIVE, "OBJETIVO", "OBJECTIVE") \
    X(S_ST_COMMANDS, "COMANDOS DO CAPÍTULO", "CHAPTER COMMANDS") \
    X(S_ST_HINT, "IDEIA DO CAPÍTULO (F12: mais ajuda)", "IDEA OF THE CHAPTER (F12: more help)") \
    X(S_ST_LOCKED, "Capítulo bloqueado. Vença o capítulo anterior para liberar (ou pressione U para liberar tudo).", \
                   "Chapter locked. Win the previous chapter to unlock (or press U to unlock all).") \
    X(S_ST_UNLOCKED_ALL, "Todos os capítulos da história foram liberados para treino.", \
                         "All story chapters unlocked for training.") \
    X(S_ST_PROGRESS, "%d de %d capítulos concluídos", "%d of %d chapters cleared") \
    X(S_ST_RECORD, "Concluído %dx · melhor: %d turnos", "Cleared %dx · best: %d turns") \
    X(S_ST_RECORD_BATTLE, "Concluído %dx · melhor saldo: %+d pts", "Cleared %dx · best lead: %+d pts") \
    X(S_ST_HELP, "↑↓ escolher  Enter jogar  C cutscene  G guia  U liberar  F12 R-07  Esc voltar", \
                 "↑↓ choose  Enter play  C cutscene  G guide  U unlock  F12 R-07  Esc back") \
    X(S_ST_WON_NEXT, "Capítulo concluído! F8 avança para: %s (Esc volta ao Modo História).", \
                     "Chapter cleared! F8 advances to: %s (Esc returns to Story Mode).") \
    X(S_ST_WON_ALL, "Campanha concluída! O Setor 7 está salvo. Esc volta ao Modo História.", \
                    "Campaign complete! Sector 7 is saved. Esc returns to Story Mode.") \
    X(S_PR_TITLE, "ARENA · PRÁTICA INDEPENDENTE", "ARENA · INDEPENDENT PRACTICE") \
    X(S_PR_INTRO, "Pratique livremente para batalhas sem depender do progresso do RatStudio.", \
                  "Practice freely for battles independently of RatStudio progression.") \
    X(S_PR_FREE_BATTLE, "Batalha Livre (API completa · configurar rival e mapa)", \
                        "Free Battle Sandbox (full API · configure rival and map)") \
    X(S_PR_STORY_MODE, "Modo História (Crônicas do Setor 7 · 10 capítulos)", \
                       "Story Mode (Sector 7 Chronicles · 10 chapters)") \
    X(S_PR_HELP, "↑↓ escolher  Enter abrir  Esc fechar", "↑↓ choose  Enter open  Esc close") \
    X(S_HELP_GUIAS, "  guias    Academia do R-07: tutoriais, perfil e dicas", \
                    "  guides   R-07's Academy: tutorials, profile & tips") \
    X(S_TERM_WELCOME3, "Novo aqui? Digite 'guias'. Para saber por onde seguir, 'rota'.", \
                       "New here? Type 'guides'. To see where to go next, 'route'.") \
    X(S_GD_TITLE, "ACADEMIA DO R-07 · TUTORIAIS E GUIAS INTERATIVOS", \
                  "R-07'S ACADEMY · INTERACTIVE TUTORIALS & GUIDES") \
    X(S_GD_CHECKIN_TITLE, "PERFIL DO OPERADOR · CHECK-IN COM R-07", \
                          "OPERATOR PROFILE · R-07 CHECK-IN") \
    X(S_GD_CHECKIN_INTRO, "Squeak! Três perguntas rápidas para eu montar sua trilha ideal (nada fica travado!).", \
                          "Squeak! Three quick questions so I can tailor your ideal path (nothing is ever locked!).") \
    X(S_GD_CHECKIN_HELP, "↑↓ ou 1-3 escolhem  Enter confirma  Esc pular para a Academia", \
                         "↑↓ or 1-3 choose  Enter confirms  Esc skip to Academy") \
    X(S_GD_RESULT_TITLE, "SUA TRILHA PERSONALIZADA", "YOUR TAILORED PATH") \
    X(S_GD_PROFILE_FMT, "Perfil: %s · Term: %s · Editor: %s · Código: %s", \
                        "Profile: %s · Term: %s · Editor: %s · Code: %s") \
    X(S_GD_SUGGEST_DIFF, "Dificuldade sugerida para começar: %s", \
                         "Suggested starting difficulty: %s") \
    X(S_GD_RESULT_CTA, "Enter: abrir a Academia com seus módulos recomendados (♦)", \
                       "Enter: open the Academy with your recommended modules (♦)") \
    X(S_GD_HUB_LIST, "MÓDULOS E TUTORIAIS", "MODULES & TUTORIALS") \
    X(S_GD_HUB_PREVIEW, "SOBRE ESTE MÓDULO", "ABOUT THIS MODULE") \
    X(S_GD_RECOMMENDED, "♦ Recomendado para o seu perfil", "♦ Recommended for your profile") \
    X(S_GD_CARDS_COUNT, "%d cartões interativos", "%d interactive cards") \
    X(S_GD_HAS_LIVE, "Inclui tour prático ao vivo com R-07!", "Includes a live hands-on tour with R-07!") \
    X(S_GD_HAS_SANDBOX, "Inclui sandbox prático do editor (sem medo de errar)!", \
                        "Includes a live hands-on editor sandbox (fear-free practice!)") \
    X(S_GD_HAS_WHITEBOARD, "Inclui Lousa Viva animada desenhada pelo R-07!", \
                           "Includes animated R-07 Whiteboard diagrams!") \
    X(S_GD_HUB_HELP, "↑↓ escolher  Enter abrir  S ir ao sugerido  R rota  P refazer perfil  F9 manual  Esc voltar", \
                     "↑↓ choose  Enter open  S go to suggested  R route  P retake profile  F9 manual  Esc back") \
    X(S_GD_CARD_PROGRESS, "Cartão %d/%d", "Card %d/%d") \
    X(S_GD_QUIZ_HDR, "MINI-DESAFIO (aperte 1, 2 ou 3):", "MINI-CHALLENGE (press 1, 2 or 3):") \
    X(S_GD_CARD_HELP, "←→ cartão  Espaço/Tab animar lousa  1-3 desafio  Enter prática/próximo  Esc módulos", \
                      "←→ card  Space/Tab step diagram  1-3 quiz  Enter practice/next  Esc modules") \
    X(S_GD_NEXT_CARD, "→ ou Enter: próximo cartão", "→ or Enter: next card") \
    X(S_GD_DONE_MOD, "Enter ou Esc: voltar à lista de módulos", "Enter or Esc: back to module list") \
    X(S_GD_SB_TITLE, "SANDBOX DO EDITOR · EXPERIMENTE SEM MEDO COM R-07", \
                     "EDITOR SANDBOX · EXPERIMENT FEARLESSLY WITH R-07") \
    X(S_GD_SB_EDITOR, "treino.c (pode mexer à vontade!)", "practice.c (edit freely!)") \
    X(S_GD_SB_PANEL, "TREINO COM R-07", "R-07 COACH") \
    X(S_GD_SB_HELP, "Setas/Mouse mover  Ctrl+Z desfazer  Alt+Shift+F organizar  F5 rodar  Ctrl+R reiniciar  Esc sair", \
                    "Arrows/Mouse move  Ctrl+Z undo  Alt+Shift+F format  F5 run  Ctrl+R reset  Esc exit") \
    X(S_CONF_TITLE, "CONFIRMAR SAÍDA", "CONFIRM EXIT") \
    X(S_CONF_TO_TITLE, "Voltar ao menu principal? Seu progresso é salvo automaticamente.", \
                       "Return to the main menu? Your progress is saved automatically.") \
    X(S_CONF_TO_DESK, "Voltar ao terminal do RatOS? Suas alterações serão salvas.", \
                      "Return to the RatOS terminal? Your changes will be saved.") \
    X(S_CONF_TO_STORY, "Voltar ao Modo História (Crônicas do Setor 7)?", \
                       "Return to Story Mode (Sector 7 Chronicles)?") \
    X(S_CONF_TO_CATALOG, "Voltar ao Catálogo Competitivo?", \
                         "Return to the Competitive Catalog?") \
    X(S_CONF_TO_BACK, "Voltar para a tela anterior?", \
                      "Return to the previous screen?") \
    X(S_CONF_YES, "Sim, voltar", "Yes, go back") \
    X(S_CONF_NO, "Continuar aqui", "Stay here") \
    X(S_CONF_HELP, "Enter/S confirmar  Esc/N cancelar  ←→ alternar", \
                   "Enter/Y confirm  Esc/N cancel  ←→ switch") \
    X(S_HELP_CATALOGO, "  catalogo clássicos de algoritmos, com conquistas", \
                       "  catalog  Competitive catalog (LeetCode classics · achievements)") \
    X(S_CAT_TITLE, "CATÁLOGO · PROGRAMAÇÃO COMPETITIVA (CONQUISTAS)", \
                   "CATALOG · COMPETITIVE PROGRAMMING (ACHIEVEMENTS)") \
    X(S_CAT_STATS, "%d/%d AC · %d/%d Conquistas", "%d/%d AC · %d/%d Achievements") \
    X(S_CAT_LIST, "DESAFIOS CLÁSSICOS (%d)", "CLASSIC CHALLENGES (%d)") \
    X(S_CAT_EMPTY, "Nenhum problema com esse filtro. Aperte R para limpar.", \
                   "No problems match this filter. Press R to reset.") \
    X(S_CAT_ACH_WIN, "CONQUISTAS DO CATÁLOGO", "CATALOG ACHIEVEMENTS") \
    X(S_CAT_ACH_HDR, "Conquistas exclusivas (não travam Estúdio, Arena nem História)", \
                     "Exclusive achievements (never gate Studio, Arena or Story)") \
    X(S_CAT_ACH_NOTE, "Modo competitivo puro: focado em algoritmos e conquistas.", \
                      "Pure competitive mode: focused on algorithms & achievements.") \
    X(S_CAT_EXAMPLE, "EXEMPLO:", "EXAMPLE:") \
    X(S_CAT_HINT_HDR, "DICA %d/%d: %s", "HINT %d/%d: %s") \
    X(S_CAT_SOLVED, "● Resolvido! Melhor: %d passos (par: %d)", \
                    "● Solved! Best: %d steps (par: %d)") \
    X(S_CAT_SOLVED_PAR, "♦ Resolvido dentro do par! Melhor: %d passos (par: %d)", \
                        "♦ Solved under par! Best: %d steps (par: %d)") \
    X(S_CAT_OPEN_CTA, "▸ Enter: abrir no RatStudio e programar em C", \
                      "▸ Enter: open in RatStudio and code in C") \
    X(S_CAT_HELP, "↑↓ escolher  Enter abrir  D dificuldade  T tag  A conquistas  H dica  F12 R-07  Esc volta", \
                  "↑↓ choose  Enter open  D difficulty  T tag  A achievements  H hint  F12 R-07  Esc back") \
    X(S_CAT_AC_BANNER, "AC! %d/%d casos · %d passos (par %d) · Conquistas: %d/%d", \
                       "AC! %d/%d cases · %d steps (par %d) · Achievements: %d/%d") \
    X(S_CAT_ACH_NEW, "♦ NOVA CONQUISTA DESBLOQUEADA: %s!", \
                     "♦ NEW ACHIEVEMENT UNLOCKED: %s!")

#endif
