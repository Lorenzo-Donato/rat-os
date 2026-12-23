/* The Academy: the editor's sandbox, a file to practice the keys on. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/difficulty.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "scenes/editor_view.h"
#include "scenes/game.h"
#include "scenes/guide_parts.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "vm/vm.h"

static EditorSandbox guide_box;

SplitDrag guide_sandbox_split;

static const char *const sandbox_starter[LANG_COUNT] = {
    "// 1. Escreva seu nome aqui: \n"
    "// 2. Apague a palavra BUG desta linha!\n"
    "#include <stdio.h>\n"
    "\n"
    "int main(void) {\n"
    "    int ratos = 4\n"
    "    printf(\"Editor dominado! Ratos: %d\\n\", ratos);\n"
    "    return 0;\n"
    "}\n",
    "// 1. Write your name here: \n"
    "// 2. Delete the word BUG from this line!\n"
    "#include <stdio.h>\n"
    "\n"
    "int main(void) {\n"
    "    int rats = 4\n"
    "    printf(\"Editor mastered! Rats: %d\\n\", rats);\n"
    "    return 0;\n"
    "}\n",
};

void guide_sandbox_reset(void)
{
    Lang lang = i18n_lang();
    if (!guide_box.ed.ready) {
        editor_view_init(&guide_box.ed, NULL, 0);
    }
    buffer_set_text(&guide_box.ed.buf, sandbox_starter[lang]);
    buffer_move_to(&guide_box.ed.buf, (TextPos){0, buffer_line_length(&guide_box.ed.buf, 0)}, false);
    guide_box.ed.top = 0;
    guide_box.ed.error = 0;
    guide_box.ed.mark = 0;
    guide_box.start_lines = buffer_line_count(&guide_box.ed.buf);
    memset(guide_box.done, 0, sizeof guide_box.done);
    guide_box.ran = false;
    guide_box.run_ok = false;
    guide_box.saw_error = false;
    snprintf(guide_box.feedback, sizeof guide_box.feedback, "%s",
             lang == LANG_EN
                 ? "Relax! Nothing here breaks your save. Start typing on line 1 or try erasing BUG on line 2!"
                 : "Relaxe! Nada aqui estraga seu save. Comece digitando na linha 1 ou apagando BUG na linha 2!");
    guide_box.output[0] = 0;
}

static int sandbox_done_count(void)
{
    int n = 0;
    for (int i = 0; i < SANDBOX_STEPS; i++) n += guide_box.done[i];
    return n;
}

int guide_sandbox_left_w(const Grid *g)
{
    int def_w = g->cols >= 100 ? (g->cols * 54) / 100 : g->cols / 2;
    int max_w = g->cols - 34;
    if (max_w < 34) max_w = 34;
    return split_resolve(&guide_sandbox_split, def_w, 34, max_w);
}

static void sandbox_run(App *app)
{
    Lang lang = i18n_lang();
    char src[8192];
    buffer_get_text(&guide_box.ed.buf, src, sizeof src);
    VmResult res;
    vm_run(src, &res);
    guide_box.ran = true;
    guide_box.run_ok = res.ok;
    if (!res.ok) {
        guide_box.ed.error = res.diag.line;
        guide_box.saw_error = true;
        vm_format_diag(&res.diag, lang == LANG_EN ? "practice.c" : "treino.c", guide_box.output, sizeof guide_box.output);
        snprintf(guide_box.feedback, sizeof guide_box.feedback, "%s",
                 lang == LANG_EN
                     ? "Awesome! You just met a real syntax error safely! Look at the ✗ line — add ';' after 4 and press F5 again!"
                     : "Oba! Você acabou de ver um erro de sintaxe sem susto! Veja a linha com ✗ — coloque ';' após o 4 e aperte F5!");
        beeper_play(&app->beeper, BEEP_KEY);
    } else {
        guide_box.ed.error = 0;
        guide_box.done[4] = true;
        snprintf(guide_box.output, sizeof guide_box.output, "%.255s",
                 res.output[0] != 0 ? res.output : (lang == LANG_EN ? "(ran cleanly!)" : "(rodou limpinho!)"));
        snprintf(guide_box.feedback, sizeof guide_box.feedback, "%s",
                 lang == LANG_EN
                     ? "SQUEAK! Compiled and ran cleanly! The editor is officially your friend — keep tinkering or Esc when ready!"
                     : "SQUEAK! Compilou e rodou perfeitamente! O editor já é seu amigo — continue brincando ou aperte Esc quando quiser!");
        beeper_play(&app->beeper, BEEP_SEAL);
    }
}

void guide_sandbox_input(App *app)
{
    Lang lang = i18n_lang();
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (!editor_view_escape(&guide_box.ed)) {
            guide_state.view = GD_CARD;
            beeper_play(&app->beeper, BEEP_KEY);
        }
        key_discard_text();
        return;
    }
    if (key_run()) {
        sandbox_run(app);
        key_discard_text();
        return;
    }
    if (key_ctrl() && IsKeyPressed(KEY_R)) {
        guide_sandbox_reset();
        beeper_play(&app->beeper, BEEP_KEY);
        key_discard_text();
        return;
    }

    int redo_before = guide_box.ed.buf.redo.count;
    int lines_before = buffer_line_count(&guide_box.ed.buf);
    bool formatted = key_alt() && key_shift() && IsKeyPressed(KEY_F);
    bool commented = key_ctrl() && IsKeyPressed(KEY_SLASH);
    int did = editor_view_input(&guide_box.ed, app);

    if (did != 0) {
        guide_box.ed.error = 0;
        char src[8192];
        buffer_get_text(&guide_box.ed.buf, src, sizeof src);
        if (!guide_box.done[0]) {
            guide_box.done[0] = true;
            snprintf(guide_box.feedback, sizeof guide_box.feedback, "%s",
                     lang == LANG_EN
                         ? "Nice! Typing feels easy, right? Now move down to line 2 and erase the word BUG!"
                         : "Boa! Digitar é super leve, né? Agora desça para a linha 2 e apague a palavra BUG!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
        if (!guide_box.done[1] && strstr(src, "BUG") == NULL) {
            guide_box.done[1] = true;
            snprintf(guide_box.feedback, sizeof guide_box.feedback, "%s",
                     lang == LANG_EN
                         ? "BUG squashed! Now test your safety net: press Ctrl+Z to watch something you erased magically come back!"
                         : "BUG eliminado! Agora teste sua rede de segurança: aperte Ctrl+Z e veja o texto voltar como mágica!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
        if (!guide_box.done[2] && guide_box.ed.buf.redo.count > redo_before) {
            guide_box.done[2] = true;
            snprintf(guide_box.feedback, sizeof guide_box.feedback, "%s",
                     lang == LANG_EN
                         ? "Ctrl+Z worked! You can NEVER ruin a file here. Try Enter for a new line or Alt+Shift+F to tidy spacing!"
                         : "Ctrl+Z funcionou! Você NUNCA estraga um arquivo aqui. Teste Enter (nova linha) ou Alt+Shift+F (organizar)!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
        if (!guide_box.done[3] && (buffer_line_count(&guide_box.ed.buf) > lines_before || buffer_line_count(&guide_box.ed.buf) > guide_box.start_lines || formatted || commented)) {
            guide_box.done[3] = true;
            snprintf(guide_box.feedback, sizeof guide_box.feedback, "%s",
                     lang == LANG_EN
                         ? "Look how smoothly the editor helps! Last step: press F5 (break it on purpose first, then add ';' after 4)!"
                         : "Viu como o editor ajuda? Último passo: aperte F5 (veja o erro de perto primeiro, depois coloque ';' após o 4)!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
    }
    int lw = guide_sandbox_left_w(&app->grid);
    int ed_rows = app->grid.rows - 4;
    int ed_cols = lw - EDITOR_GUTTER - 3;
    if (ed_rows > 1 && ed_cols > 8) {
        editor_view_follow(&guide_box.ed, ed_rows, ed_cols);
    }
}

void guide_sandbox_draw(App *app)
{
    static const char *const task_labels[SANDBOX_STEPS][LANG_COUNT] = {
        {"1. Digite algo na linha 1 (use setas ou mouse)",
         "1. Type anything on line 1 (arrows or mouse)"},
        {"2. Apague a palavra BUG da linha 2 (Backspace/Del)",
         "2. Erase the word BUG on line 2 (Backspace/Del)"},
        {"3. Teste sua rede de segurança: aperte Ctrl+Z!",
         "3. Test your safety net: press Ctrl+Z (Undo)!"},
        {"4. Aperte Enter (nova linha) ou Alt+Shift+F",
         "4. Press Enter (new line) or Alt+Shift+F"},
        {"5. Aperte F5, veja o erro ✗, ponha ';' e rode!",
         "5. Press F5, meet the ✗ error, add ';' & run!"},
    };

    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    int done_n = sandbox_done_count();

    char hdr[128];
    snprintf(hdr, sizeof hdr, "%s (%d/%d)", tr(S_GD_SB_TITLE), done_n, SANDBOX_STEPS);
    guide_draw_top_bar(app, hdr);

    int lw = guide_sandbox_left_w(g);
    int rx = lw + 1;
    int rw = g->cols - rx;
    int win_h = g->rows - 2;

    editor_view_draw(&guide_box.ed, g, 0, 1, lw, win_h, tr(S_GD_SB_EDITOR), true);
    grid_window(g, rx, 1, rw, win_h, tr(S_GD_SB_PANEL), BOX_SINGLE, guide_ink(PAL_PHOSPHOR));

    int x = rx + 2;
    int w = rw - 4;
    int y = 3;

    guide_draw_r07(g, x, y, app, done_n == SANDBOX_STEPS || guide_box.run_ok);
    char prog[64];
    snprintf(prog, sizeof prog, lang == LANG_EN ? "Progress: %d / %d" : "Progresso: %d / %d",
             done_n, SANDBOX_STEPS);
    grid_print_n(g, x + 8, y, prog, w - 8, guide_ink(PAL_AMBER));
    int frows = grid_print_wrapped(g, x + 8, y + 1, w - 8, 5, guide_box.feedback, guide_ink(PAL_SIGNAL));
    y += (frows + 1 > 4 ? frows + 2 : 5);

    grid_hline(g, x, y++, w, 0x2500, guide_ink(PAL_DIM));
    for (int i = 0; i < SANDBOX_STEPS && y < g->rows - 6; i++) {
        const char *mark = guide_box.done[i] ? "\xe2\x97\x8f" /* ● */ : "\xe2\x97\x8b" /* ○ */;
        Style st = guide_ink(guide_box.done[i] ? PAL_SIGNAL : PAL_PHOSPHOR);
        char line[128];
        snprintf(line, sizeof line, "%s %s", mark, task_labels[i][lang]);
        y += grid_print_wrapped(g, x, y, w, 2, line, st);
    }

    int out_y = g->rows - 6;
    if (out_y > y) {
        grid_hline(g, x, out_y++, w, 0x2500, guide_ink(PAL_DIM));
        const char *olbl = guide_box.ran
            ? (guide_box.run_ok ? (lang == LANG_EN ? "Program output (F5):" : "Saída do programa (F5):")
                         : (lang == LANG_EN ? "Compiler clue (F5):" : "Pista do compilador (F5):"))
            : (lang == LANG_EN ? "Tip: press F5 anytime to test!" : "Dica: aperte F5 quando quiser testar!");
        grid_print_n(g, x, out_y++, olbl, w, guide_ink(guide_box.ran && !guide_box.run_ok ? PAL_AMBER : PAL_NOTE));
        if (guide_box.output[0] != 0) {
            grid_print_wrapped(g, x, out_y, w, 3, guide_box.output,
                               guide_ink(guide_box.run_ok ? PAL_SIGNAL : PAL_AMBER));
        }
    }

    split_v_draw(&guide_sandbox_split, g, lw, 1, g->rows - 2);
    guide_draw_bottom_bar(g, tr(S_GD_SB_HELP));
}
