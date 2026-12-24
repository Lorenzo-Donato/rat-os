#ifndef RATOS_STRINGS_MENUS_H
#define RATOS_STRINGS_MENUS_H

/* The strings of the shell, the menus, saves and the tutorial. Included by core/i18n.h only. */
#define RATOS_STRINGS_MENUS(X) \
    X(S_HELP_8, "  arena    o treino: uma colônia, uma ideia por campo", \
                "  arena    the training: one colony, one idea per field") \
    X(S_HELP_15, "  batalha  o jogo inteiro: sua colônia contra outra", \
                 "  battle   the whole game: your colony against another") \
    X(S_HELP_12, "  edit bot.c   abre o arquivo no editor; build compila", \
                 "  edit bot.c   opens the file in the editor; build compiles") \
    X(S_HELP_13, "  ls cd pwd tree cat mkdir touch rm mv: os seus arquivos", \
                 "  ls cd pwd tree cat mkdir touch rm mv: your files") \
    X(S_HELP_14, "Tab completa o que você digita; ↑ traz de volta o anterior.", \
                 "Tab completes what you type; ↑ brings back the last line.") \
    X(S_SH_USAGE, "%s: falta dizer em quê. Exemplo: %s", "%s: it needs a name. Example: %s") \
    X(S_SH_ONLY_ARENA, "Na pasta pessoal (~) só existe arena/. Entre nela com: cd arena", \
                       "The home folder (~) only holds arena/. Enter it with: cd arena") \
    X(S_SH_C_INPUT, "Aqui entram comandos. Escreva C em estudio ou abra arena e use F2 para editar o bot.", "Type commands here. Write C in studio or open arena and press F2 to edit your bot.") \
    X(S_SH_BEFORE_RM, "Antes de apagar bot.c", "Before removing bot.c") \
    X(S_SH_RESTORE_RM, "bot.c removido. Para recuperar o projeto inteiro, use restore %d.", "Removed bot.c. Use restore %d to recover the whole project.") \
    X(S_SH_IS_SOURCE, "%s é código-fonte: um texto que você lê. A máquina só executa depois que ele é compilado.", \
                      "%s is source code: text for you to read. The machine only runs it after it is compiled.") \
    X(S_SH_IS_HEADER, "%s é um cabeçalho: só declara o que outros arquivos usam, e entra na compilação com #include.", \
                      "%s is a header: it only declares what other files use, and joins the build through #include.") \
    X(S_SH_HOW_TO_RUN, "Tente: edit %s para mudar, build para compilar, e arena para ver os ratos executarem (F7).", \
                       "Try: edit %s to change it, build to compile, and arena to watch the rats run it (F7).") \
    X(S_SH_LIST_FILES, "ls mostra os arquivos desta pasta.", "ls shows the files in this folder.") \
    X(S_SH_NO_BINARY, "Aqui não há executáveis soltos: build compila o projeto todo, e os ratos o executam na arena.", \
                      "There are no loose executables here: build compiles the whole project, and the rats run it in the arena.") \
    X(S_SH_DID_YOU_MEAN, "Você quis dizer %s?", "Did you mean %s?") \
    X(S_VC_KEPT, "Versão %d guardada.", "Version %d kept.") \
    X(S_VC_NOT_KEPT, "Não consegui guardar a versão. Nada mudou.", "Could not keep the version. Nothing changed.") \
    X(S_VC_SAME, "Nada mudou desde a última versão.", "Nothing changed since the last version.") \
    X(S_VC_EMPTY, "Nenhuma versão ainda. Guarde uma com: commit o que mudou", \
                  "No versions yet. Keep one with: commit what changed") \
    X(S_VC_LOG_HINT, "diff 2 mostra o que mudou desde a versão 2; restore 2 volta para ela.", \
                     "diff 2 shows what changed since version 2; restore 2 goes back to it.") \
    X(S_VC_NO_VERSION, "Essa versão não existe. log mostra as que há.", "There is no such version. log shows them.") \
    X(S_VC_NEW_FILE, "(novo)", "(new)") \
    X(S_VC_GONE_FILE, "(apagado)", "(deleted)") \
    X(S_VC_MORE, "... e mais %d linha(s)", "... and %d more line(s)") \
    X(S_VC_NO_CHANGE, "Nada mudou desde a versão %d.", "Nothing changed since version %d.") \
    X(S_VC_BEFORE_RESTORE, "antes de voltar para a versão %d", "before going back to version %d") \
    X(S_VC_RESTORED, "O projeto voltou para a versão %d.", "The project went back to version %d.") \
    X(S_VC_BAD_NAME, "Um nome tem até 24 letras, números, - ou _, sem espaços.", \
                     "A name has up to 24 letters, digits, - or _, without spaces.") \
    X(S_VC_NO_FOLDER, "O jogo está sem pasta de dados (--no-save).", "The game has no data folder (--no-save).") \
    X(S_VC_EXPORTED, "Projeto escrito em trocas/%s.wt, na pasta de dados do jogo:", "Project written to trocas/%s.wt, in the game's data folder:") \
    X(S_VC_NOT_WRITTEN, "Não consegui escrever %s", "Could not write %s") \
    X(S_VC_NOT_READ, "Não há um projeto inteiro em %s", "There is no whole project in %s") \
    X(S_VC_BEFORE_IMPORT, "antes de importar %.24s", "before importing %.24s") \
    X(S_VC_IMPORTED, "%s agora é o seu projeto neste campo.", "%s is now your project in this field.") \
    X(S_VC_CHALLENGED, "%s é o próximo rival. batalha abre a partida.", "%s is the next rival. battle opens the match.") \
    X(S_VC_NO_TESTS, "Nenhum teste. Crie tests/bot.c com funções void test_nome(void); F4 na Arena mostra como.", \
                     "No tests. Create tests/bot.c with functions void test_name(void); F4 in the Arena shows how.") \
    X(S_VC_FAILED, "erro", "fail") \
    X(S_VC_TESTS, "%d de %d teste(s) passaram", "%d of %d test(s) passed") \
    X(S_BT_VISITOR, "Visita: %s", "Visitor: %s") \
    X(S_HELP_16, "  test         roda os testes da pasta tests/", "  test         runs the tests in tests/") \
    X(S_HELP_17, "  commit log diff restore: versões do seu projeto", "  commit log diff restore: versions of your project") \
    X(S_HELP_18, "  export import desafiar: troque projetos com amigos", "  export import challenge: trade projects with friends") \
    X(S_SH_SEE_HELP, "ajuda mostra os comandos.", "help shows the commands.") \
    X(S_STATUS_OPERATOR, "operador: %s", "operator: %s") \
    X(S_HELPBAR, "F1 idioma  F2 CRT  F3 movimento  F4 contraste  F9 manual  F11 tela cheia  ESC menu", \
                 "F1 language  F2 CRT  F3 motion  F4 contrast  F9 handbook  F11 fullscreen  ESC menu") \
    X(S_HELP_6, "  menu     tela inicial: saves e configurações", "  menu     title screen: saves and settings") \
    X(S_HELP_9, "  manual   o Manual do Operador: teclas, C e o que fazer se travar", \
                "  handbook the Operator's Handbook: keys, C and what to do when stuck") \
    X(S_HELP_10, "  tutorial o treino com R-07 (salva e sai do jogo)", "  tutorial the practice with R-07 (saves and leaves)") \
    X(S_HELP_11, "  sair     desliga o RatOS", "  exit     shuts RatOS down") \
    X(S_KEY_HANDBOOK, "F9 manual", "F9 help") \
    X(S_STUDIO_CHANGED, "Código alterado. F5 testa a nova versão.", "Code changed. F5 tests the new version.") \
    X(S_STUDIO_CLEAR, "Ctrl+R restaurar código   Ctrl+Z desfazer   PgUp/PgDn passo", "Ctrl+R reset code   Ctrl+Z undo   PgUp/PgDn step") \
    X(S_STUDIO_DEBUG, "Ctrl+B marcar/desmarcar   Ctrl+J próxima   Ctrl+Shift+J anterior   PgUp/PgDn passo", \
                      "Ctrl+B toggle breakpoint   Ctrl+J next   Ctrl+Shift+J previous   PgUp/PgDn step") \
    X(S_STUDIO_FOCUS, "F10 sai do foco  F5 rodar  Ctrl+B parada  Ctrl+R restaurar código  Ctrl+Z desfazer  F9 manual", \
                      "F10 exit focus  F5 run  Ctrl+B breakpoint  Ctrl+R reset code  Ctrl+Z undo  F9 handbook") \
    X(S_STUDIO_MARK, "Ponto de parada na linha %d. F5 testa e abre a primeira parada gravada.", \
                     "Breakpoint on line %d. F5 tests and opens the first recorded stop.") \
    X(S_STUDIO_UNMARK, "Ponto removido da linha %d.", "Removed breakpoint on line %d.") \
    X(S_STUDIO_HIT, "Parada na linha %d  |  passo %d/%d  |  Ctrl+J avança   Ctrl+Shift+J volta", \
                    "Stopped at line %d  |  step %d/%d  |  Ctrl+J next   Ctrl+Shift+J previous") \
    X(S_STUDIO_NO_HIT, "Sem outra parada na execução gravada. Ctrl+B marca a linha do cursor.", \
                       "No other stop in the recorded run. Ctrl+B marks the cursor line.") \
    X(S_STUDIO_SHORT, "Fim do trecho gravado. Há mais passos fora do registro.", "End of the recorded trace. More steps ran beyond it.") \
    X(S_STUDIO_RUN_AGAIN, "F5 atualiza a execução antes de navegar pelas paradas.", "Press F5 to refresh the run before visiting breakpoints.") \
    X(S_STUDIO_DONE, "[OK] EXERCÍCIO CONCLUÍDO   %d/%d casos   %d passos/caso   meta %d   fazenda +%d", \
                     "[OK] EXERCISE COMPLETE   %d/%d cases   %d steps/case   target %d   farm +%d") \
    X(S_STUDIO_POINTS, "Paradas (%d)", "Breakpoints (%d)") \
    X(S_STUDIO_HELP, "F5 rodar  F6 trilha  F7 memória  F8 avançar  F10 foco  Ctrl+E ajuda  Ctrl+B parada  Ctrl+R reset", \
                     "F5 run  F6 trail  F7 memory  F8 next  F10 focus  Ctrl+E explain  Ctrl+B breakpoint  Ctrl+R reset") \
    X(S_STUDIO_HELP_LIST, "↑↓ escolhem  Enter abre  ESC ou F6 fecha", "↑↓ choose  Enter opens  ESC or F6 closes") \
    X(S_STUDIO_READY, "Pronto. F5 roda a missão; F6 mostra a trilha; F9 abre o manual.", \
                      "Ready. F5 runs the mission; F6 shows the trail; F9 opens the handbook.") \
    X(S_STUDIO_PASS, "Missão concluída. A fazenda produziu. F8 abre a próxima.", "Mission complete. The farm produced. F8 opens the next one.") \
    X(S_STUDIO_DAILY, "Missão concluída. Esta parcela já rendeu o máximo de hoje. F8 abre a próxima.", \
                      "Mission complete. This plot already gave its best today. F8 opens the next one.") \
    X(S_STUDIO_NEXT, "F8 abre a próxima missão: %s.", "F8 opens the next mission: %s.") \
    X(S_STUDIO_NEXT_FIELD, "F8 leva essa ideia para a Arena: %s.", "F8 takes this idea to the Arena: %s.") \
    X(S_STUDIO_RESET, "Código inicial de volta. Ctrl+Z desfaz.", "Back to the first code. Ctrl+Z undoes it.") \
    X(S_STUDIO_LINT, "Linha %d: %s", "Line %d: %s") \
    X(S_WORD_OTHER_STUDIO, "%s é da Arena; aqui só há ler(), a biblioteca C e a missão.", \
                           "%s is the Arena's; here there is only ler(), the C library and the mission.") \
    X(S_WORD_LOCKED, "%s: nesta run, só com o módulo %s.", "%s: in this run, only with the module %s.") \
    X(S_CARD_WHERE_COLONY, "Onde: quando as regras de colônia rodam.", "Where: where the colony rules run.") \
    X(S_CARD_WHERE_RUN, "Onde: numa run.", "Where: in a run.") \
    X(S_CARD_MODULE, "Módulo: %s.", "Module: %s.") \
    X(S_ED_BLOCK, "bloco", "block") \
    X(S_ED_SUGGEST_HELP, "Tab aceita  ↑↓ escolhem", "Tab accepts  ↑↓ choose") \
    X(S_AR_HELP_CODE, "Ctrl+P joga  F7 turno  F5 compilar  F6 erro  F8 seguir  Ctrl+B parada  Ctrl+T arquivos  F10 foco", \
                      "Ctrl+P plays  F7 turn  F5 build  F6 error  F8 next  Ctrl+B breakpoint  Ctrl+T files  F10 focus") \
    X(S_TT_CONTINUE, "Continuar: %s", "Continue: %s") \
    X(S_TT_NEW, "Novo jogo", "New game") \
    X(S_TT_LOAD, "Carregar jogo", "Load game") \
    X(S_TT_HANDBOOK, "Manual do Operador", "Operator's Handbook") \
    X(S_TT_OPTIONS, "Configurações", "Settings") \
    X(S_TT_QUIT, "Sair", "Quit") \
    X(S_TT_HELP, "↑↓ escolhem  Enter confirma  G guias do R-07", "↑↓ choose  Enter confirms  G R-07 guides") \
    X(S_TT_NO_SAVE, "Sem pasta de saves: o progresso vale só até fechar o jogo.", "No save folder: progress lasts only until the game closes.") \
    X(S_TT_OPTIONS_HELP, "↑↓ escolhem  Enter ou ←→ mudam  ESC volta", "↑↓ choose  Enter or ←→ change  ESC goes back") \
    X(S_OPT_LANG, "Idioma", "Language") \
    X(S_OPT_LANG_NAME, "Português", "English") \
    X(S_OPT_KEYS, "Teclas mostradas", "Keys shown") \
    X(S_OPT_KEYS_NOTE, "Ctrl+1 a Ctrl+9 sempre valem por F1 a F9. ^5 na tela quer dizer Ctrl+5.", \
                       "Ctrl+1 to Ctrl+9 always stand for F1 to F9. ^5 on screen means Ctrl+5.") \
    X(S_OPT_CRT, "Efeito CRT", "CRT effect") \
    X(S_OPT_REST, "Suavizar o CRT ao ler código", "Soften the CRT over code") \
    X(S_OPT_MOTION, "Movimento reduzido", "Reduced motion") \
    X(S_OPT_CONTRAST, "Alto contraste", "High contrast") \
    X(S_OPT_AUDIO, "Som", "Sound") \
    X(S_OPT_MUSIC, "Música", "Music") \
    X(S_OPT_VOLUME, "Volume", "Volume") \
    X(S_OPT_MUSIC_VOLUME, "Volume da música", "Music volume") \
    X(S_OPT_SFX_VOLUME, "Volume dos efeitos", "Effects volume") \
    X(S_OPT_CRT_SOFT, "suave", "soft") \
    X(S_OPT_CRT_NORMAL, "normal", "normal") \
    X(S_OPT_CRT_STRONG, "forte", "strong") \
    X(S_OPT_SIZE, "Tamanho da letra e da janela", "Text and window size") \
    X(S_OPT_SIZE_AUTO, "automático", "automatic") \
    X(S_OPT_FULLSCREEN, "Tela cheia", "Fullscreen") \
    X(S_ON, "ligado", "on") \
    X(S_OFF, "desligado", "off") \
    X(S_SV_EMPTY, "espaço livre", "free slot") \
    X(S_SV_MISSIONS, "%d de %d etapas", "%d of %d stages") \
    X(S_SV_DETAIL, "%s · %dh%02d de jogo · fazenda: %d unidades", "%s · %dh%02d played · farm: %d units") \
    X(S_SV_DATE, "%d/%m/%Y %H:%M", "%Y-%m-%d %H:%M") \
    X(S_SV_HELP, "↑↓ escolhem  Enter joga  Del apaga  ESC volta", "↑↓ choose  Enter plays  Del deletes  ESC goes back") \
    X(S_SV_FULL, "Os 6 espaços estão ocupados. Apague um com Del para começar outro jogo.", \
                 "All 6 slots are taken. Delete one with Del to start another game.") \
    X(S_SV_CONFIRM, "Apagar \"%s\" para sempre? S apaga, qualquer outra tecla cancela.", \
                    "Delete \"%s\" forever? Y deletes, any other key cancels.") \
    X(S_SV_DELETED, "Save apagado.", "Save deleted.") \
    X(S_SV_FAILED, "Falha ao salvar. Confira o espaço livre e as permissões.", "Save failed. Check free space and permissions.") \
    X(S_SV_RECOVERED, "Save recuperado de uma cópia de segurança.", "Save recovered from a backup copy.") \
    X(S_SV_INCOMPATIBLE, "Save de uma versão mais nova do RatOS: protegido contra sobrescrita.", \
                         "Save from a newer RatOS version: protected from overwrite.") \
    X(S_SV_NEWER_TAG, "versão mais nova", "newer version") \
    X(S_SV_LEGACY, "Meu jogo", "My game") \
    X(S_NEW_ASK, "R-07: Squeak! A colônia tem 312 ratos. Como a gente chama quem opera a máquina?", \
                 "R-07: Squeak! The colony has 312 rats. What do we call whoever runs the machine?") \
    X(S_NEW_NAME, "Nome: ", "Name: ") \
    X(S_NEW_DEFAULT, "Rato 313", "Rat 313") \
    X(S_NEW_HINT, "Em branco, você será %s. Na mesa, digite estudio para começar a trilha.", \
                  "Leave it blank to be %s. At the desk, type studio to start the trail.") \
    X(S_NEW_HELP, "← → dificuldade  Enter começa  ESC volta", "← → difficulty  Enter starts  ESC goes back") \
    X(S_TU_TITLE, "R-07 · %d/%d", "R-07 · %d/%d") \
    X(S_TU_SKIP, "Ctrl+H esconde  Ctrl+Q sai", "Ctrl+H hides  Ctrl+Q leaves") \
    X(S_TU_UNFOLD, "Ctrl+H abre", "Ctrl+H opens") \
    X(S_TU_LEAVE, "Sair do tutorial e voltar à tela inicial? Dá para fazer de novo quando quiser.", \
                  "Leave the tutorial and go back to the title screen? You can take it again whenever you like.") \
    X(S_TU_LEAVE_ASK, "ENTER sai   ESC continua aqui", "ENTER leaves   ESC stays here") \
    X(S_TU_HOLDS, "No tutorial a trilha fica parada: siga o pedido de R-07. Ctrl+Q volta à tela inicial.", \
                  "In the tutorial the trail stands still: follow what R-07 asks. Ctrl+Q goes back to the title screen.") \
    X(S_TU_PASS, "Funcionou! À direita, por que funciona.", "It worked! On the right, why it works.") \
    X(S_TU_FIELD, "Campo vencido em %d turnos!", "Field won in %d turns!") \
    X(S_TT_TUTORIAL, "Tutorial (5 minutos)", "Tutorial (5 minutes)") \
    X(S_TT_FIRST, "Primeira vez aqui? O tutorial mostra o essencial.", "First time here? The tutorial shows the essentials.") \
    X(S_HB_TITLE, "MANUAL DO OPERADOR", "OPERATOR'S HANDBOOK") \
    X(S_HB_SEARCH, "buscar: ", "search: ") \
    X(S_HB_SEARCH_EMPTY, "digite para buscar", "type to search") \
    X(S_HB_NONE, "Nada com essa palavra. Tente outra, ou apague para ver tudo.", "Nothing with that word. Try another, or erase it to see everything.") \
    X(S_HB_HELP, "↑↓ página  PgUp/PgDn ou Alt+←→ rolam  digite busca  Tab guiado/completo  ESC fecha", \
                 "↑↓ page  PgUp/PgDn or Alt+←→ scroll  type to search  Tab guided/full  ESC closes") \
    X(S_HB_GUIDED, "Guiado", "Guided") \
    X(S_HB_FULL, "Completo", "Full") \
    X(S_HB_COMING, "%d tópicos serão revelados durante a progressão.", "%d topics will be revealed as you progress.") \
    X(S_HB_HIDDEN, "Tab mostra: %s", "Tab shows: %s") \
    X(S_HB_HIDDEN_MORE, "Tab mostra: %s e mais %d", "Tab shows: %s and %d more") \
    X(S_HB_NEWS, "Novo no manual (F9): %s", "New in the Handbook (F9): %s") \
    X(S_HB_NEW, "Ainda não apresentado na sua jornada. Leia quando quiser.", \
                "Not yet presented on your journey. Read it whenever you like.") \
    X(S_HB_DISCOVERED, "Descoberto", "Discovered") \
    X(S_HB_PRACTICED, "Praticado", "Practiced") \
    X(S_HB_MASTERED, "Consolidado", "Consolidated") \
    X(S_HB_DONE, " · atividades feitas: %d", " · activities done: %d") \
    X(S_HB_CURRENT, " · assunto atual", " · current topic") \
    X(S_HB_HINT, "Dica desta missão: %s", "Hint for this mission: %s") \
    X(S_AR_TITLE, "RATS: ARENA", "RATS: ARENA") \
    X(S_AR_WS_OPS, "F1 Operações", "F1 Operations") \
    X(S_AR_WS_CODE, "F2 Worktree", "F2 Worktree") \
    X(S_AR_WS_DIAG, "F3 RatMonitor", "F3 RatMonitor") \
    X(S_AR_WS_DOCS, "F4 Documentação", "F4 Docs") \
    X(S_AR_DIR_TRACE, "%s na linha %d. Teste d >= 0 antes de agir. F3 mostra a origem. %s", \
                      "%s on line %d. Check d >= 0 before acting. Trace it in F3. %s") \
    X(S_STUDIO_ALLOC, "3 inteiros ocupam 12 bytes na RatVM. Teste v != NULL antes de ler v[i].", \
                       "3 integers take 12 bytes in RatVM. Check v != NULL before reading v[i].") \
    X(S_STUDIO_READ, "ler() consome um valor. Guarde-o numa variável para usá-lo de novo.", \
                      "ler() consumes one value. Store it in a variable to use it again.") \
    X(S_STUDIO_PRINT, "Cada %d imprime um inteiro. printf(\"%d\", 3 + 2) mostra 5.", \
                       "Each %d prints an integer. printf(\"%d\", 3 + 2) prints 5.")

#endif
