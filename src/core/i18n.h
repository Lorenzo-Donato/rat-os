#ifndef RATOS_I18N_H
#define RATOS_I18N_H

typedef enum {
    LANG_PT,
    LANG_EN,
    LANG_COUNT
} Lang;

/* Every player-facing string, with Portuguese and English side by side so
 * a missing translation is visible in review. X(id, pt, en) */
#define RATOS_STRINGS(X) \
    X(S_BIOS_TITLE, "RATOS BIOS v0.87   (c) 1987 Colônia Unida dos Roedores", \
                    "RATOS BIOS v0.87   (c) 1987 United Rodent Colony") \
    X(S_BIOS_CPU, "Processador: R-8088 a 4,77 MHz, refrigerado por ventilador e esperança", \
                  "Processor: R-8088 at 4.77 MHz, cooled by a fan and hope") \
    X(S_MEMTEST, "Teste de memória:", "Memory test:") \
    X(S_DEV_KEYBOARD, "Controlador de teclado", "Keyboard controller") \
    X(S_DEV_MONITOR, "Monitor de fósforo verde P1", "P1 green phosphor monitor") \
    X(S_DEV_TAPE, "Unidade de fita 0 (arquivo morto)", "Tape drive 0 (dead archive)") \
    X(S_DEV_TAPE_NOTE, "sem resposta", "no response") \
    X(S_DEV_SECTOR7, "Setor 7 da memória", "Memory sector 7") \
    X(S_DEV_SECTOR7_NOTE, "endereços apontam para lugar nenhum", "addresses point nowhere") \
    X(S_DEV_COLONY, "Colônia de operadores", "Operator colony") \
    X(S_DEV_COLONY_NOTE, "312 ratos ativos", "312 rats active") \
    X(S_STATUS_OK, "[  OK  ]", "[  OK  ]") \
    X(S_STATUS_WARN, "[ ???? ]", "[ ???? ]") \
    X(S_STATUS_FAIL, "[FALHA ]", "[ FAIL ]") \
    X(S_LOADING_KERNEL, "Carregando RATOS.SYS", "Loading RATOS.SYS") \
    X(S_TAGLINE, "Todo byte tem uma história. Todo ponteiro leva a algum lugar.", \
                 "Every byte has a story. Every pointer leads somewhere.") \
    X(S_SUBTAGLINE, "Uma máquina obsoleta. Um sistema impossível. Uma colônia de ratos mantendo tudo vivo.", \
                    "An obsolete machine. An impossible operating system. A colony of rats keeping it alive.") \
    X(S_PRESS_ENTER, "Pressione ENTER para assumir o terminal", "Press ENTER to take over the terminal") \
    X(S_SKIP_HINT, "qualquer tecla acelera", "any key speeds up") \
    X(S_STATUS_OPERATOR, "operador: novato", "operator: rookie") \
    X(S_WIN_TERMINAL, "TERMINAL", "TERMINAL") \
    X(S_WIN_MEMORY, "MEMÓRIA · SETOR 7", "MEMORY · SECTOR 7") \
    X(S_WIN_CORRIDOR, "CORREDOR DE DADOS", "DATA CORRIDOR") \
    X(S_WIN_STUDIO, "RATSTUDIO", "RATSTUDIO") \
    X(S_WIN_EDITOR, "CÓDIGO · missao1.c", "CODE · missao1.c") \
    X(S_WIN_MISSION, "MISSÃO", "MISSION") \
    X(S_WIN_OUTPUT, "SAÍDA", "OUTPUT") \
    X(S_STUDIO_HELP, "F5 rodar missão  Ctrl+S salvar  Ctrl+Z desfazer  ESC voltar", \
                     "F5 run mission  Ctrl+S save  Ctrl+Z undo  ESC back") \
    X(S_STUDIO_READY, "Pronto. F5 roda a missão.", "Ready. F5 runs the mission.") \
    X(S_STUDIO_SAVED, "Salvo em missao1.c.", "Saved to missao1.c.") \
    X(S_STUDIO_SAVE_FAIL, "Não consegui salvar o arquivo.", "Could not save the file.") \
    X(S_STUDIO_PASS, "Missão concluída. A fazenda produziu.", "Mission complete. The farm produced.") \
    X(S_STUDIO_FAIL, "Ainda não. Veja o retorno ao lado.", "Not yet. See the feedback on the side.") \
    X(S_FARM_LINE, "Fazenda: %d unidades · %d rodadas", "Farm: %d units · %d runs") \
    X(S_FARM_IDLE, "Enquanto você estava fora, a fazenda produziu %d unidades.", "While you were away, the farm produced %d units.") \
    X(S_MEM_HEADER, "Memória %d/%d · linha %d", "Memory %d/%d · line %d") \
    X(S_MEM_NONE, "(nenhuma variável viva)", "(no live variables)") \
    X(S_MEM_EMPTY, "Memória: F5 roda e PgUp/PgDn anda", "Memory: F5 runs, PgUp/PgDn steps") \
    X(S_HELP_7, "  estudio  abre a RatStudio: editor e primeira missão", \
                "  studio   opens RatStudio: editor and the first mission") \
    X(S_HELPBAR, "F1 idioma  F2 CRT  F3 movimento  F4 contraste  F11 tela cheia  ESC sair", \
                 "F1 language  F2 CRT  F3 motion  F4 contrast  F11 fullscreen  ESC quit") \
    X(S_TERM_WELCOME1, "RatOS 0.1 · shell provisório do operador", "RatOS 0.1 · provisional operator shell") \
    X(S_TERM_WELCOME2, "Digite 'ajuda' para ver os comandos.", "Type 'help' to see the commands.") \
    X(S_HELP_1, "  ajuda    mostra esta lista", "  help     shows this list") \
    X(S_HELP_2, "  limpar   limpa o terminal", "  clear    clears the terminal") \
    X(S_HELP_3, "  idioma   alterna português e inglês", "  lang     switches Portuguese and English") \
    X(S_HELP_4, "  crt      liga ou desliga o efeito CRT", "  crt      turns the CRT effect on or off") \
    X(S_HELP_5, "  boot     reinicia a máquina", "  boot     restarts the machine") \
    X(S_HELP_6, "  sair     desliga o RatOS", "  exit     shuts RatOS down") \
    X(S_TERM_UNKNOWN, "comando desconhecido: ", "unknown command: ") \
    X(S_TERM_ABOUT, "RatOS: aprenda C dentro de uma máquina habitada por ratos.", \
                    "RatOS: learn C inside a machine inhabited by rats.") \
    X(S_TERM_NO_COMPILER, "Compilador C: ainda não restaurado. Volte na fase F2.", \
                          "C compiler: not restored yet. Come back in phase F2.") \
    X(S_TERM_CRT_ON, "Efeito CRT ligado.", "CRT effect on.") \
    X(S_TERM_CRT_OFF, "Efeito CRT desligado.", "CRT effect off.") \
    X(S_TERM_LANG, "Idioma: português.", "Language: English.") \
    X(S_MEM_LEGEND, "?? = endereço instável", "?? = unstable address") \
    X(S_MEM_READER, "R-07 está lendo", "R-07 is reading") \
    X(S_RAT_LINE1, "R-07: Squeak. Você é o novo operador? O setor 7 está desaparecendo.", \
                   "R-07: Squeak. Are you the new operator? Sector 7 is disappearing.") \
    X(S_RAT_LINE2, "R-07: Os endereços de lá apontam para lugar nenhum. Precisamos de alguém que fale C.", \
                   "R-07: Its addresses point nowhere. We need someone who speaks C.") \
    X(S_UNIT_RAT, "rato %d", "rat %d") \
    X(S_UNIT_BUG, "inseto %d", "bug %d") \
    X(S_EV_MOVED, "%s andou para (%d,%d).", "%s moved to (%d,%d).") \
    X(S_EV_INVALID, "%s: ação recusada (linha %d): %s.", "%s: action refused (line %d): %s.") \
    X(S_EV_COLLISION, "%s ficou parado: %s também queria (%d,%d) e teve a vez neste turno.", \
                      "%s stayed put: %s also wanted (%d,%d) and had the turn this time.") \
    X(S_EV_BLOCKED, "%s não andou: %s ficou parado em (%d,%d).", "%s did not move: %s stayed at (%d,%d).") \
    X(S_EV_SWAP, "%s e %s tentaram trocar de lugar; ninguém passa pelo outro.", \
                 "%s and %s tried to swap places; nobody walks through anybody.") \
    X(S_EV_GATHERED, "%s pegou 1 byte em (%d,%d) (carga %d).", "%s took 1 byte at (%d,%d) (cargo %d).") \
    X(S_EV_CONTESTED, "%s chegou tarde ao depósito (%d,%d): os bytes acabaram antes da sua vez.", \
                      "%s was late to the deposit (%d,%d): the bytes ran out before its turn.") \
    X(S_EV_DEPLETED, "O depósito em (%d,%d) se esgotou.", "The deposit at (%d,%d) ran dry.") \
    X(S_EV_FULL, "%s está com a carga cheia (%d/%d).", "%s has a full load (%d/%d).") \
    X(S_EV_DELIVERED, "%s entregou %d byte(s) no ninho.", "%s delivered %d byte(s) to the nest.") \
    X(S_EV_BITE, "%s mordeu %s: -%d de vida.", "%s bit %s: -%d health.") \
    X(S_EV_DIED, "%s caiu em (%d,%d).", "%s fell at (%d,%d).") \
    X(S_EV_EATEN, "%s comeu %d byte(s) do ninho.", "%s ate %d byte(s) from the nest.") \
    X(S_EV_SPAWNED, "Um inseto saiu de uma fresta em (%d,%d).", "A bug crawled out of a crack at (%d,%d).") \
    X(S_EV_SEEN, "A colônia avistou %s em (%d,%d).", "The colony spotted %s at (%d,%d).") \
    X(S_EV_SCRIPT, "%s: o programa falhou na linha %d e o rato ficou parado. Veja F3.", \
                  "%s: the program failed at line %d and the rat stood still. See F3.") \
    X(S_EV_WON, "A colônia guardou %d bytes. Vitória.", "The colony stored %d bytes. Victory.") \
    X(S_EV_LOST_TIME, "O tempo acabou com %d de %d bytes guardados.", "Time ran out with %d of %d bytes stored.") \
    X(S_EV_LOST_COLONY, "Nenhum rato de pé. A colônia perdeu o setor.", "No rat left standing. The colony lost the sector.") \
    X(S_REF_BAD_DIR, "a direção %d não existe (use NORTH, EAST, SOUTH ou WEST)", \
                     "direction %d does not exist (use NORTH, EAST, SOUTH or WEST)") \
    X(S_REF_WALL, "há uma parede em (%d,%d)", "there is a wall at (%d,%d)") \
    X(S_REF_EDGE, "(%d,%d) fica fora do mapa", "(%d,%d) is off the map") \
    X(S_REF_NOT_DEPOSIT, "não há migalhas em (%d,%d)", "there are no crumbs at (%d,%d)") \
    X(S_REF_CARGO_FULL, "a carga já está cheia (%d/%d)", "the load is already full (%d/%d)") \
    X(S_REF_NOT_NEST, "o ninho não fica em (%d,%d)", "the nest is not at (%d,%d)") \
    X(S_REF_CARGO_EMPTY, "não há carga para entregar", "there is nothing to deliver") \
    X(S_REF_NO_TARGET, "não há ninguém em (%d,%d) para morder", "nobody is at (%d,%d) to bite") \
    X(S_REF_FRIENDLY, "não se morde um rato da própria colônia", "rats do not bite their own colony") \
    X(S_REF_INTO_THING, "(%d,%d) é um depósito ou o ninho: não dá para andar por cima", \
                        "(%d,%d) is a deposit or the nest: you cannot walk onto it")

typedef enum {
#define RATOS_STRING_ID(id, pt, en) id,
    RATOS_STRINGS(RATOS_STRING_ID)
#undef RATOS_STRING_ID
    S_COUNT
} StrId;

void i18n_set_lang(Lang lang);
Lang i18n_lang(void);
const char *i18n_lang_code(Lang lang);

/* The string for id in the current language. */
const char *tr(StrId id);

#endif
