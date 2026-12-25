/* F2 Worktree: the tree, the tabs, the editor and what they say. */
#include <stdio.h>
#include <string.h>

#include "arena/api_words.h"
#include "arena/round_words.h"
#include "arena/word_help.h"
#include "core/complete.h"
#include "scenes/arena/board.h"
#include "scenes/arena/code.h"
#include "scenes/arena/code_parts.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/ui.h"
#include "scenes/todo_notes.h"
#include "story/story.h"
#include "term/split.h"

/* --- drawing ---------------------------------------------------------------- */

static void code_draw_tree(const ArenaSession *s, Grid *g, int lw)
{
    const Style *st = arena_styles();
    int h = g->rows - 2 - 1;
    Style frame = code_view.tree_focus ? st[ST_FRAME] : st[ST_DIM];
    grid_window(g, 0, 1, lw, h, tr(S_AR_WIN_TREE), BOX_SINGLE, frame);
    const Worktree *wt = &s->project->wt;
    int rows = h - 2;
    int top = code_view.tree_sel >= rows ? code_view.tree_sel - rows + 1 : 0;
    for (int i = top; i < wt->count && i - top < rows; i++) {
        const WtNode *n = &wt->nodes[i];
        char line[80];
        int depth = wt_depth(n->path);
        snprintf(line, sizeof line, "%*s%s%s", depth * 2, "", wt_basename(n->path), n->is_dir ? "/" : "");
        bool open = tabs_find(&s->tabs, n->path) >= 0;
        Style row = i == code_view.tree_sel && code_view.tree_focus ? st[ST_SEL]
                : n->is_dir ? st[ST_WARM]
                : open ? st[ST_TEXT]
                       : st[ST_FRAME];
        grid_print_n(g, 2, 2 + (i - top), line, lw - 4, row);
    }
    char usage[48];
    snprintf(usage, sizeof usage, "%d/%d · %zuK", wt->count, WT_MAX_NODES, (wt->total + 1023) / 1024);
    grid_print_n(g, 2, h, usage, lw - 4, st[ST_DIM]);
}

static void code_draw_tab_bar(const TabSet *tabs, Grid *g, int x)
{
    const Style *st = arena_styles();
    for (int i = 0; i < MAX_TABS; i++) {
        const Tab *t = &tabs->at[i];
        if (!t->open) {
            continue;
        }
        char label[WT_PATH_BYTES + 4];
        snprintf(label, sizeof label, " %s%s ", wt_basename(t->path), t->ed.buf.dirty ? "*" : "");
        x += grid_print(g, x, 1, label, i == tabs->current ? st[ST_SEL] : st[ST_DIM]) + 1;
    }
}

/* Lights the path of the rat being followed, while the text is still
 * the one that ran. */
static void light_last_turn(const ArenaSession *s, Tab *t)
{
    const BotReport *r = &s->match.reports[s->rat];
    t->ed.lines = NULL;
    t->ed.mark = 0;
    if (s->by_hand || s->match.arena.turn == 0 || session_stale(s) ||
        bot_source(&s->bot, t->path, &t->ed.lines_file) == NULL) {
        return;
    }
    t->ed.lines = &r->lines;
    if (r->intent.kind != ACT_NONE && r->acted_in == t->ed.lines_file) {
        t->ed.mark = r->intent.line;
        t->ed.mark_color = arena_op_color(r->intent.kind);
    }
}

/* Right after a turn the editor shows the line that acted, or the last
 * one that ran; otherwise, the cursor. */
static void scroll_editor(const ArenaSession *s, EditorView *ed, int rows, int cols)
{
    TextPos at = buffer_cursor(&ed->buf);
    if (code_view.seen_turn != s->match.arena.turn) {
        code_view.seen_turn = s->match.arena.turn;
        ed->scrolled = false;
        code_view.show_action = true;
        code_view.cursor = at;
    }
    if (ed->scrolled || at.row != code_view.cursor.row || at.col != code_view.cursor.col || ed->lines == NULL) {
        code_view.show_action = false;
    }
    editor_view_follow(ed, rows, cols);
    if (!code_view.show_action) {
        return;
    }
    int line = ed->mark;
    for (int n = buffer_line_count(&ed->buf); n > 0 && line == 0; n--) {
        line = vm_line_ran(ed->lines, ed->lines_file, n) ? n : 0;
    }
    if (line > 0) {
        editor_view_reveal(ed, line, rows, cols);
    }
}

/* What the game wrote in this file, to tell its TODOs from the player's. */
static bool file_live(const ArenaSession *s, const char *path, LiveCode *out)
{
    return desk_run(s) ? desk_file_live(s, path, out) : strcmp(path, "bot.c") == 0 && arena_live(s, out);
}

static void code_draw_editor(const ArenaSession *s, Tab *t, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    if (t == NULL) {
        grid_window(g, x, y, w, h, "", BOX_SINGLE, st[ST_DIM]);
        grid_print_n(g, x + 2, y + 1, tr(S_AR_NO_FILE), w - 4, st[ST_DIM]);
        return;
    }
    char title[WT_PATH_BYTES + 8];
    snprintf(title, sizeof title, "%s%s", t->path, t->ed.buf.dirty ? " *" : "");
    const VmDiag *d = s->mistake[0] != 0 ? &code_view.mistake : &s->bot.result.diag;
    bool wrong = s->mistake[0] != 0 || (!s->bot.ok && !session_stale(s));
    t->ed.related_line = d->related_line;
    t->ed.error = wrong && strcmp(d->file, t->path) == 0 ? d->line : 0;
    int marked[BREAKS_MAX];
    t->ed.breaks = marked;
    t->ed.break_count = breaks_in(&s->breaks, t->path, marked);
    light_last_turn(s, t);
    LiveCode live;
    todo_notes(&t->ed, file_live(s, t->path, &live) ? &live : NULL);
    t->ed.words = round_words(&s->match.arena, &t->ed.word_count);
    scroll_editor(s, &t->ed, h - 2, w - 2 - EDITOR_GUTTER);
    editor_view_draw(&t->ed, g, x, y, w, h, title, !code_view.tree_focus);
    t->ed.break_count = 0;
    t->ed.breaks = NULL;
}

static bool name_char(uint32_t c)
{
    return c == '_' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/* What the game's word under the cursor means, or the call that holds the
 * cursor while its arguments are written. False if it is none. */
static bool code_draw_word(ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const Tab *t = tabs_current(&s->tabs);
    if (t == NULL) {
        return false;
    }
    const Buffer *b = &t->ed.buf;
    const TextPos at = buffer_cursor(b);
    int from = at.col;
    char word[40];
    size_t n = 0;
    while (from > 0 && name_char(buffer_char(b, (TextPos){at.row, from - 1}))) {
        from--;
    }
    for (int c = from; n + 1 < sizeof word && name_char(buffer_char(b, (TextPos){at.row, c})); c++) {
        word[n++] = (char)buffer_char(b, (TextPos){at.row, c});
    }
    word[n] = 0;
    const ApiWord *info = n > 0 ? api_word(word) : NULL;
    if (info == NULL) {
        const KnownWord *call = complete_call_at(b, t->ed.words, t->ed.word_count);
        if (call != NULL) {
            info = api_word(call->name);
        }
    }
    if (info == NULL) {
        return false;
    }
    char text[400];
    if (!word_help(&s->match.arena, info->name, text, sizeof text)) {
        return false;
    }
    char signature[96];
    const KnownWord known = {info->name, info->usage, info->tone};
    const bool is_call = complete_signature(&known, signature, sizeof signature);
    const Style *st = arena_styles();
    int used = grid_print(g, x, y, is_call ? signature : info->name, st[ST_WARM]);
    grid_print_wrapped(g, x + used + 2, y, w - used - 2, rows, text, st[ST_TEXT]);
    return true;
}

/* Why the word under the cursor cannot be written here, when the help above
 * is not already saying what it does: a module the run did not take. */
static bool code_draw_notice(ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const Tab *t = tabs_current(&s->tabs);
    char notice[300];
    if (t == NULL || !word_notice(&t->ed.buf, t->ed.words, t->ed.word_count, WORD_PLACE_ARENA, session_locks(s), notice,
                                 sizeof notice)) {
        return false;
    }
    grid_print_wrapped(g, x, y, w, rows, notice, arena_styles()[ST_WARM]);
    return true;
}

void code_draw(ArenaSession *s, Grid *g)
{
    if (code_alone(s)) {
        code_draw_editor(s, tabs_current(&s->tabs), g, 0, 0, g->cols, s->bottom);
        return;
    }
    static Split side_split;
    const SplitRow columns = code_columns(g);
    const SplitRow lines = code_lines(s);
    const SplitRow side = split_lines(&side_split, BOARD_Y, g->rows - 2 - BOARD_Y, 0, 2, (SplitPane[]){{BOARD_H, 6}, {0, 5}});
    const int lw = columns.size[0];
    const int x = columns.at[1], w = columns.size[1];
    const int y = lines.at[0], h = lines.size[0], bh = lines.size[1];
    if (code_in_tree(s)) {
        code_draw_tree(s, g, lw);
    } else {
        BoardLook look = {VIEW_MAP, ZOOM_NEAR, false, 0, 0};
        board_draw(s, g, &look, lw, side.size[0]);
        const int y0 = side.at[1];
        if (story_active() >= 0) {
            objective_draw(s, g, 0, y0, lw, g->rows - 2 - y0, -1, NULL);
        } else if (desk_run(s)) {
            run_small_draw(s, g, 0, y0, lw, g->rows - 2 - y0);
        } else if (session_battle(s) && s->match.arena.round_every > 0) {
            round_small_draw(s, g, 0, y0, lw, g->rows - 2 - y0);
        } else if (session_battle(s)) {
            board_draw_minimap(s, g, &look, 0, y0, lw, g->rows - 2 - y0);
        } else {
            objective_draw(s, g, 0, y0, lw, g->rows - 2 - y0, -1, NULL);
        }
    }
    grid_unclip(g); /* the tabs are outside the panes */
    code_draw_tab_bar(&s->tabs, g, x + 1);
    code_draw_editor(s, tabs_current(&s->tabs), g, x, y, w, h);
    arena_draw_build(s, g, x, y + h, w, bh);
    if (bh >= 4) {
        if (s->bot.ok && s->bot.result.warning_count == 0 && s->mistake[0] == 0) {
            if (!code_draw_word(s, g, x + 2, y + h + 2, w - 4, bh - 3)) {
                desk_run(s) ? run_words_draw(s, g, x + 2, y + h + 2, w - 4, bh - 3) : round_idea_draw(s, g, x + 2, y + h + 2, w - 4, bh - 3);
            }
        } else {
            code_draw_notice(s, g, x + 2, y + h + 2, w - 4, bh - 3);
        }
    }
    split_show(g, &columns, 1, s->bottom - 1);
    split_show(g, &lines, lw, g->cols - 1);
    if (!code_in_tree(s)) {
        split_show(g, &side, 0, lw - 1);
    }
}
