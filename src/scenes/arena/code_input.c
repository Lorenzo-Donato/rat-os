/* F2 Worktree: the keys, and the check while the player types. */
#include "app/keys.h"
#include "arena/api_words.h"
#include "arena/bot_tests.h"
#include "arena/round_words.h"
#include "arena/run_code.h"
#include "arena/word_help.h"
#include "core/complete.h"
#include "scenes/arena/board.h"
#include "scenes/arena/code.h"
#include "scenes/arena/code_parts.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/ui.h"
#include "scenes/split.h"

#define CHECK_AFTER 0.8   /* seconds without typing */

/* --- input ------------------------------------------------------------------ */

static void code_tree_input(ArenaSession *s)
{
    const Worktree *wt = &s->project->wt;
    if (key_hit(KEY_UP) && code_view.tree_sel > 0) {
        code_view.tree_sel--;
    }
    if (key_hit(KEY_DOWN) && code_view.tree_sel < wt->count - 1) {
        code_view.tree_sel++;
    }
    const WtNode *n = code_selected(wt);
    if (IsKeyPressed(KEY_ENTER) && n != NULL && !n->is_dir) {
        code_open(s, n->path);
    }
    if (IsKeyPressed(KEY_N)) {
        code_prompt_start(PROMPT_NEW_FILE, "");
    } else if (IsKeyPressed(KEY_D)) {
        code_prompt_start(PROMPT_NEW_DIR, "");
    } else if (IsKeyPressed(KEY_R) && n != NULL) {
        code_prompt_start(PROMPT_MOVE, n->path);
    } else if (IsKeyPressed(KEY_DELETE) && n != NULL) {
        code_prompt_start(PROMPT_DELETE, "");
    }
    key_discard_text();
}

/* Ctrl shortcuts of the editor. Returns true if one was used. */
static bool tab_shortcuts(ArenaSession *s)
{
    if (!key_ctrl()) {
        return false;
    }
    if (IsKeyPressed(KEY_W)) {
        session_sync(s);
        tabs_close_current(&s->tabs);
        code_view.tree_focus = tabs_current(&s->tabs) == NULL;
    } else if (IsKeyPressed(KEY_TAB)) {
        tabs_next(&s->tabs);
    } else if (IsKeyPressed(KEY_F)) {
        code_prompt_start(PROMPT_FIND, code_view.find_text);
    } else if (IsKeyPressed(KEY_G)) {
        code_find_next(s);
    } else if (IsKeyPressed(KEY_B)) {
        code_mark_line(s);
    } else {
        return false;
    }
    return true;
}

static void editor_input(ArenaSession *s, App *app)
{
    if (tab_shortcuts(s)) {
        return;
    }
    EditorView *ed = &tabs_current(&s->tabs)->ed;
    int rows = code_alone(s) ? s->bottom - 2 : s->bottom - code_build_h(s) - 4;
    int page = key_page();
    if (page != 0) {
        editor_view_page(ed, rows, page);
        return;
    }
    int before = buffer_line_count(&ed->buf);
    int row = ed->buf.row;
    if (editor_view_input(ed, app) != 0) {
        int top = ed->buf.row < row ? ed->buf.row : row;
        breaks_shift(&s->breaks, tabs_current(&s->tabs)->path, top + 1, buffer_line_count(&ed->buf) - before);
        code_view.unchecked = true;
        code_view.idle = 0.0;
        s->mistake[0] = 0;
        if (s->desk.tried) {
            desk_rehearsal_end(s); /* whoever writes has seen enough */
        }
    }
}

/* A moment after the typing stops: saves, and compiles apart from the
 * build the rats are using, to mark a mistake before the player runs. */
void code_check(ArenaSession *s, double dt)
{
    static BotProgram trial;
    code_view.idle += dt;
    if (!code_view.unchecked || code_view.idle < CHECK_AFTER) {
        return;
    }
    code_view.unchecked = false;
    s->mistake[0] = 0;
    if (session_save(s, true) && !session_check(s, &trial)) {
        code_view.mistake = trial.result.diag;
        vm_format_diag(&code_view.mistake, "arena", s->mistake, sizeof s->mistake);
    }
}

void code_input(ArenaSession *s, App *app)
{
    if (!code_alone(s)) {
        const Grid *g = &app->grid;
        int lw = code_left_w(g);
        int bh = code_build_h(s);
        int max_lw = g->cols - 42;
        int max_bh = s->bottom - 10;
        if (max_bh > 14) max_bh = 14;
        bool drag_v = split_v_update(&code_tree_split, &app->pointer, g->cols, lw,
                                     1, s->bottom - 1, 20, max_lw < 20 ? 20 : max_lw, false);
        bool drag_h = !drag_v && split_h_update(&code_build_split, &app->pointer, s->bottom,
                                                s->bottom - bh, lw, g->cols - 1,
                                                4, max_bh < 4 ? 4 : max_bh, true);
        if (drag_v || drag_h) {
            return;
        }
    }
    Tab *tab = tabs_current(&s->tabs);
    if (tab && app->pointer.pressed && app->pointer.x >= tab->ed.x && app->pointer.x < tab->ed.x + tab->ed.cols &&
        app->pointer.y >= tab->ed.y && app->pointer.y < tab->ed.y + tab->ed.rows) {
        code_view.tree_focus = false;
    }
    if (key_focus()) {
        code_view.alone = !code_alone(s);
        code_view.tree_focus = false;
    } else if (key_ctrl() && IsKeyPressed(KEY_T)) {
        code_view.tree_focus = !code_in_tree(s) || tabs_current(&s->tabs) == NULL;
    } else if (key_f(6)) {
        code_go_to_error(s);
    } else if (key_ctrl() && IsKeyPressed(KEY_S)) {
        session_save(s, false);
    } else if (key_ctrl() && IsKeyPressed(KEY_R)) {
        code_run_tests(s, app);
    } else if (code_in_tree(s)) {
        code_view.tree_focus = true;
        code_tree_input(s);
    } else {
        editor_input(s, app);
    }
}
