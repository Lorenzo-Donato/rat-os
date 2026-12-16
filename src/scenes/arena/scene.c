#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arena/arena.h"
#include "arena/bot.h"
#include "arena/scenarios.h"
#include "core/i18n.h"
#include "core/project.h"
#include "scenes/arena_docs.h"
#include "scenes/editor_view.h"
#include "scenes/scenes.h"
#include "term/utf8.h"

/* Rats: Arena. Four workspaces share one state, so switching never loses
 * the open file, the cursor, the board position or the running match:
 *   F1 Operations   the board, the colony, the events, the turn controls
 *   F2 Worktree     the project's files and the editor
 *   F3 Diagnostics  what every rat decided, the build, the match history
 *   F4 Docs         the API and the rules
 * The scene only shows and asks; the rules live in arena/, the program
 * runs through arena/bot, and the files live in the shared project. */

typedef enum { WS_OPS, WS_CODE, WS_DIAG, WS_DOCS } Workspace;
typedef enum { MODE_MANUAL, MODE_SEMI, MODE_AUTO, MODE_COUNT } Autonomy;
typedef enum { VIEW_MAP, VIEW_API, VIEW_RESOURCES, VIEW_COUNT } BoardView;
typedef enum { PROMPT_NONE, PROMPT_NEW_FILE, PROMPT_NEW_DIR, PROMPT_MOVE, PROMPT_FIND, PROMPT_DELETE } PromptKind;

#define MAX_TABS 4
#define HISTORY_EVENTS 256
#define HISTORY_TURNS 64
#define STOP_SEMI (STOP_DAMAGE | STOP_ENEMY | STOP_ERROR | STOP_END)
#define AUTOSAVE_SECONDS 30.0

typedef struct {
    bool open;
    char path[WT_PATH_BYTES];
    EditorView ed;
} Tab;

typedef struct {
    int turn;
    ArenaEvent ev;
} PastEvent;

typedef struct {
    int turn;
    int stored;
    int events;
    int steps;
    unsigned triggers;
} TurnSummary;

typedef struct {
    bool valid;
    int build;
    int turn;
    int stored;
    int steps;
    int refused;
} MatchSummary;

typedef struct {
    bool ready;
    Project *project;
    Workspace ws;
    char status[240];

    /* the match */
    Arena arena;
    ArenaLog log;
    BotReport reports[ARENA_MAX_UNITS];
    uint32_t seed;
    int build_number;
    Autonomy mode;
    bool running;
    double clock;
    int speed;
    int match_steps;
    PastEvent past[HISTORY_EVENTS];
    int past_count;     /* total ever added; the ring keeps the last ones */
    int log_scroll;
    TurnSummary turns[HISTORY_TURNS];
    int turn_count;
    MatchSummary previous;

    /* the board */
    int cur_x, cur_y;
    BoardView view;

    /* the worktree */
    Tab tabs[MAX_TABS];
    int tab;
    bool tree_focus;
    int tree_sel;
    PromptKind prompt;
    char prompt_buf[WT_PATH_BYTES];
    char find_text[64];
    double autosave;

    /* diagnostics and docs */
    int diag_unit;
    int doc_page;
    int doc_scroll;
} ArenaScene;

static ArenaScene S;
static BotProgram bot;   /* large: kept out of the scene struct */

static const int speeds[] = {1, 2, 4, 8, 20};
#define SPEED_COUNT ((int)(sizeof speeds / sizeof speeds[0]))

static const char *api_words[64];
static int api_word_count;

/* --- small helpers -------------------------------------------------------- */

static bool ctrl_down(void)
{
    return IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
}

static bool hit(int key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

static void say(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(S.status, sizeof S.status, fmt, ap);
    va_end(ap);
}

static const char *wt_error_text(WtError e)
{
    switch (e) {
    case WT_BAD_PATH: return tr(S_WT_BAD_PATH);
    case WT_EXISTS: return tr(S_WT_EXISTS);
    case WT_NOT_FOUND: return tr(S_WT_NOT_FOUND);
    case WT_NO_PARENT: return tr(S_WT_NO_PARENT);
    case WT_NOT_DIR: return tr(S_WT_NOT_DIR);
    case WT_IS_DIR: return tr(S_WT_IS_DIR);
    case WT_NOT_EMPTY: return tr(S_WT_NOT_EMPTY);
    case WT_FULL: return tr(S_WT_FULL);
    case WT_TOO_BIG: return tr(S_WT_TOO_BIG);
    case WT_INTO_ITSELF: return tr(S_WT_INTO_ITSELF);
    default: return "";
    }
}

static const char *dir_name(int dir)
{
    static const char *const names[] = {"NORTH", "EAST", "SOUTH", "WEST"};
    return dir >= 0 && dir < DIR_COUNT ? names[dir] : "?";
}

static const char *action_name(ActionKind k)
{
    switch (k) {
    case ACT_MOVE: return "move";
    case ACT_GATHER: return "gather";
    case ACT_DROP: return "drop";
    case ACT_ATTACK: return "attack";
    default: return "-";
    }
}

/* --- files and tabs ------------------------------------------------------- */

static Tab *current_tab(void)
{
    return S.tabs[S.tab].open ? &S.tabs[S.tab] : NULL;
}

/* Writes every open tab into the worktree. Returns false if one did not fit. */
static bool sync_tabs(void)
{
    static char text[WT_FILE_MAX + BUFFER_MAX_LINES + 1];
    bool ok = true;
    for (int i = 0; i < MAX_TABS; i++) {
        Tab *t = &S.tabs[i];
        if (!t->open) {
            continue;
        }
        size_t need = buffer_get_text(&t->ed.buf, text, sizeof text);
        WtError e = need >= sizeof text ? WT_TOO_BIG : wt_write(&S.project->wt, t->path, text);
        if (e != WT_OK) {
            say("%s: %s", t->path, wt_error_text(e));
            ok = false;
        } else {
            t->ed.buf.dirty = false;
        }
    }
    return ok;
}

static bool save_all(bool quiet)
{
    bool ok = sync_tabs();
    if (ok && !project_save(S.project)) {
        say("%s", tr(S_AR_SAVE_FAIL));
        return false;
    }
    if (ok && !quiet) {
        say("%s", tr(S_AR_SAVED));
    }
    return ok;
}

static int find_tab(const char *path)
{
    for (int i = 0; i < MAX_TABS; i++) {
        if (S.tabs[i].open && strcmp(S.tabs[i].path, path) == 0) {
            return i;
        }
    }
    return -1;
}

static bool open_file(const char *path)
{
    int t = find_tab(path);
    if (t >= 0) {
        S.tab = t;
        S.tree_focus = false;
        return true;
    }
    const char *text = wt_read(&S.project->wt, path);
    if (text == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_TABS; i++) {
        Tab *tab = &S.tabs[i];
        if (tab->open) {
            continue;
        }
        if (!tab->ed.ready && !editor_view_init(&tab->ed)) {
            return false;
        }
        buffer_set_text(&tab->ed.buf, text);
        tab->ed.buf.undo_len = 0;
        tab->ed.buf.dirty = false;
        tab->ed.top = tab->ed.left = 0;
        snprintf(tab->path, sizeof tab->path, "%s", path);
        tab->open = true;
        S.tab = i;
        S.tree_focus = false;
        return true;
    }
    say("%s", tr(S_AR_TABS_FULL));
    return false;
}

static void close_tab(int i)
{
    if (!S.tabs[i].open) {
        return;
    }
    sync_tabs();
    S.tabs[i].open = false;
    for (int k = 0; k < MAX_TABS; k++) {
        int j = (i + k) % MAX_TABS;
        if (S.tabs[j].open) {
            S.tab = j;
            return;
        }
    }
    S.tree_focus = true;
}

/* After a move or a delete, open tabs follow their files. */
static void retarget_tabs(const char *from, const char *to)
{
    size_t n = strlen(from);
    for (int i = 0; i < MAX_TABS; i++) {
        Tab *t = &S.tabs[i];
        if (!t->open) {
            continue;
        }
        bool same = strcmp(t->path, from) == 0;
        bool inside = strncmp(t->path, from, n) == 0 && t->path[n] == '/';
        if (!same && !inside) {
            continue;
        }
        if (to == NULL) {
            t->open = false;
            continue;
        }
        char moved[WT_PATH_BYTES * 2];
        snprintf(moved, sizeof moved, "%s%s", to, t->path + n);
        if (strlen(moved) < sizeof t->path) {
            memcpy(t->path, moved, strlen(moved) + 1);
        }
    }
}

/* The folder new files go into: the selected folder, or the folder of
 * the selected file. */
static void selected_folder(char *out, size_t size)
{
    out[0] = 0;
    const Worktree *wt = &S.project->wt;
    if (S.tree_sel < 0 || S.tree_sel >= wt->count) {
        return;
    }
    const WtNode *n = &wt->nodes[S.tree_sel];
    snprintf(out, size, "%s", n->path);
    if (!n->is_dir) {
        char *slash = strrchr(out, '/');
        if (slash != NULL) {
            *slash = 0;
        } else {
            out[0] = 0;
        }
    }
}

/* Coming back from the desk, where the shell may have changed files:
 * open tabs take the worktree's text again, keeping the cursor. Leaving
 * the Arena saved every tab, so nothing typed here is lost. */
static void reload_tabs(void)
{
    static char text[WT_FILE_MAX + BUFFER_MAX_LINES + 1];
    for (int i = 0; i < MAX_TABS; i++) {
        Tab *t = &S.tabs[i];
        if (!t->open) {
            continue;
        }
        const char *now = wt_read(&S.project->wt, t->path);
        if (now == NULL) {
            t->open = false;
            continue;
        }
        buffer_get_text(&t->ed.buf, text, sizeof text);
        if (strcmp(text, now) == 0) {
            continue;
        }
        int row = t->ed.buf.row;
        int col = t->ed.buf.col;
        buffer_set_text(&t->ed.buf, now);
        t->ed.buf.undo_len = 0;
        t->ed.buf.dirty = false;
        t->ed.buf.row = row < buffer_line_count(&t->ed.buf) ? row : buffer_line_count(&t->ed.buf) - 1;
        int len = buffer_line_length(&t->ed.buf, t->ed.buf.row);
        t->ed.buf.col = col < len ? col : len;
    }
    if (current_tab() == NULL) {
        for (int i = 0; i < MAX_TABS; i++) {
            if (S.tabs[i].open) {
                S.tab = i;
                break;
            }
        }
    }
}

/* --- the match -------------------------------------------------------------- */

static void collect_api_words(void)
{
    api_word_count = 0;
    for (int i = 0; i < bot_api_count() && api_word_count < 64; i++) {
        api_words[api_word_count++] = bot_api_name(i);
    }
    for (int i = 0; i < bot_const_count() && api_word_count < 64; i++) {
        api_words[api_word_count++] = bot_const_name(i);
    }
    for (int i = 0; i < CB_COUNT && api_word_count < 64; i++) {
        api_words[api_word_count++] = bot_callback_name((Callback)i);
    }
}

static MatchSummary summarize(void)
{
    MatchSummary m;
    memset(&m, 0, sizeof m);
    m.valid = S.arena.turn > 0;
    m.build = S.build_number;
    m.turn = S.arena.turn;
    m.stored = S.arena.stored;
    m.steps = S.match_steps;
    for (int i = 0; i < S.arena.unit_count; i++) {
        if (S.arena.units[i].side == SIDE_COLONY) {
            m.refused += S.arena.units[i].invalid;
        }
    }
    return m;
}

static void restart(uint32_t seed)
{
    MatchSummary now = summarize();
    if (now.valid) {
        S.previous = now;
    }
    S.seed = seed;
    arena_load(&S.arena, &scenario_migalhas, seed);
    memset(&S.log, 0, sizeof S.log);
    memset(S.reports, 0, sizeof S.reports);
    S.match_steps = 0;
    S.past_count = 0;
    S.turn_count = 0;
    S.log_scroll = 0;
    S.running = false;
    S.clock = 0.0;
    if (S.cur_x == 0 && S.cur_y == 0) {
        S.cur_x = S.arena.nest_x;
        S.cur_y = S.arena.nest_y;
    }
}

static bool build(void)
{
    sync_tabs();
    project_save(S.project);
    bool ok = bot_build(&bot, &S.project->wt);
    S.build_number++;
    if (ok) {
        say(tr(S_AR_NEW_BUILD), S.build_number, S.arena.turn + 1);
    } else {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&bot.result.diag, "arena", line, sizeof line);
        say("%s", line);
    }
    return ok;
}

/* The operator reads what the colony could know: a bug's doings show
 * only where a rat sees them. Bites on rats and bytes eaten from the
 * nest are always felt. */
static bool colony_knows(const ArenaEvent *ev)
{
    const Unit *u = arena_unit_by_id(&S.arena, ev->unit);
    if (u == NULL || u->side == SIDE_COLONY) {
        return true;
    }
    switch (ev->kind) {
    case EV_BITE:
    case EV_EATEN:
    case EV_DIED:
        return true;
    case EV_INVALID:
        return false;
    default:
        return arena_in_bounds(&S.arena, ev->x, ev->y) && S.arena.visible[ev->y][ev->x];
    }
}

static void remember_turn(void)
{
    for (int i = 0; i < S.log.count; i++) {
        if (!colony_knows(&S.log.events[i])) {
            continue;
        }
        PastEvent *p = &S.past[S.past_count % HISTORY_EVENTS];
        p->turn = S.arena.turn;
        p->ev = S.log.events[i];
        S.past_count++;
    }
    int steps = 0;
    for (int i = 0; i < S.arena.unit_count; i++) {
        steps += S.reports[i].steps;
    }
    S.match_steps += steps;
    TurnSummary *t = &S.turns[S.turn_count % HISTORY_TURNS];
    t->turn = S.arena.turn;
    t->stored = S.arena.stored;
    t->events = S.log.count;
    t->steps = steps;
    t->triggers = arena_log_triggers(&S.arena, &S.log);
    S.turn_count++;
}

static const char *trigger_reason(unsigned t)
{
    if (t & STOP_END) return tr(S_AR_WHY_END);
    if (t & STOP_ERROR) return tr(S_AR_WHY_ERROR);
    if (t & STOP_DAMAGE) return tr(S_AR_WHY_DAMAGE);
    return tr(S_AR_WHY_ENEMY);
}

static void play_turn(App *app)
{
    if (S.arena.outcome != OUTCOME_RUNNING) {
        S.running = false;
        return;
    }
    if (!bot.ok && !build()) {
        S.running = false;
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    bot_play_turn(&bot, &S.arena, &S.log, S.reports);
    remember_turn();
    S.log_scroll = 0;
    unsigned t = arena_log_triggers(&S.arena, &S.log);
    if (S.arena.outcome != OUTCOME_RUNNING) {
        S.running = false;
        say("%s", tr(S.arena.outcome == OUTCOME_WON ? S_AR_R07_WON : S_AR_R07_LOST));
        beeper_play(&app->beeper, S.arena.outcome == OUTCOME_WON ? BEEP_TICK : BEEP_FAULT);
        return;
    }
    if (S.mode == MODE_SEMI && (t & STOP_SEMI) != 0) {
        S.running = false;
        say(tr(S_AR_PAUSED_BY), S.arena.turn, trigger_reason(t));
        beeper_play(&app->beeper, BEEP_TICK);
    }
}

/* --- scene ------------------------------------------------------------------ */

void arena_enter(App *app)
{
    if (!S.ready) {
        memset(&S, 0, sizeof S);
        bot_init(&bot);
        S.project = project_arena(app->persist);
        S.speed = 1;
        S.mode = MODE_MANUAL;
        collect_api_words();
        restart(ARENA_DEFAULT_SEED);
        open_file("bot.c");
        S.ws = (Workspace)app->arena_workspace;
        build();
        say("%s", tr(S.project->from_backup ? S_AR_RECOVERED : S_AR_R07_INTRO));
        for (int t = 0; t < app->arena_turns && S.arena.outcome == OUTCOME_RUNNING; t++) {
            play_turn(app);
        }
        S.ready = true;
        return;
    }
    reload_tabs();
}

void arena_leave(App *app)
{
    (void)app;
    if (S.ready) {
        save_all(true);
    }
}

/* --- input: worktree ------------------------------------------------------- */

static void start_prompt(PromptKind kind, const char *initial)
{
    S.prompt = kind;
    snprintf(S.prompt_buf, sizeof S.prompt_buf, "%s", initial);
}

static void find_next(void)
{
    Tab *t = current_tab();
    if (t == NULL || S.find_text[0] == 0) {
        return;
    }
    Buffer *b = &t->ed.buf;
    int lines = buffer_line_count(b);
    for (int k = 0; k <= lines; k++) {
        int row = (b->row + k) % lines;
        const char *s = buffer_line(b, row);
        /* on the cursor's line, search after the cursor */
        size_t from = 0;
        if (k == 0) {
            uint32_t cp;
            for (int c = 0; c <= b->col; c++) {
                size_t used = utf8_decode(s + from, &cp);
                if (used == 0) {
                    break;
                }
                from += used;
            }
        }
        const char *hitp = strstr(s + from, S.find_text);
        if (hitp != NULL) {
            int col = 0;
            for (const char *p = s; p < hitp;) {
                uint32_t cp;
                p += utf8_decode(p, &cp);
                col++;
            }
            b->row = row;
            b->col = col;
            return;
        }
    }
    say(tr(S_AR_NOT_FOUND), S.find_text);
}

static void finish_prompt(void)
{
    Worktree *wt = &S.project->wt;
    char path[WT_PATH_BYTES];
    char folder[WT_PATH_BYTES];
    selected_folder(folder, sizeof folder);
    PromptKind kind = S.prompt;
    S.prompt = PROMPT_NONE;
    if (kind == PROMPT_FIND) {
        snprintf(S.find_text, sizeof S.find_text, "%s", S.prompt_buf);
        find_next();
        return;
    }
    if (S.prompt_buf[0] == 0) {
        return;
    }
    WtError e = wt_resolve(kind == PROMPT_MOVE ? "" : folder, S.prompt_buf, path, sizeof path);
    if (e == WT_OK && path[0] == 0) {
        e = WT_BAD_PATH;
    }
    if (e == WT_OK) {
        if (kind == PROMPT_NEW_FILE) {
            e = wt_find(wt, path) >= 0 ? WT_EXISTS : wt_touch(wt, path);
            if (e == WT_OK) {
                open_file(path);
            }
        } else if (kind == PROMPT_NEW_DIR) {
            e = wt_mkdir(wt, path);
        } else if (kind == PROMPT_MOVE && S.tree_sel >= 0 && S.tree_sel < wt->count) {
            char from[WT_PATH_BYTES];
            snprintf(from, sizeof from, "%s", wt->nodes[S.tree_sel].path);
            sync_tabs();
            e = wt_move(wt, from, path);
            if (e == WT_OK) {
                retarget_tabs(from, path);
            }
        }
    }
    if (e != WT_OK) {
        say("%s: %s", S.prompt_buf, wt_error_text(e));
        return;
    }
    int idx = wt_find(wt, path);
    if (idx >= 0) {
        S.tree_sel = idx;
    }
    project_save(S.project);
    say("%s", path);
}

static void prompt_input(void)
{
    int ch;
    while ((ch = GetCharPressed()) != 0) {
        size_t len = strlen(S.prompt_buf);
        if (S.prompt == PROMPT_DELETE) {
            if (ch == 's' || ch == 'S' || ch == 'y' || ch == 'Y') {
                Worktree *wt = &S.project->wt;
                if (S.tree_sel >= 0 && S.tree_sel < wt->count) {
                    char path[WT_PATH_BYTES];
                    snprintf(path, sizeof path, "%s", wt->nodes[S.tree_sel].path);
                    WtError e = wt_remove(wt, path, true);
                    if (e == WT_OK) {
                        retarget_tabs(path, NULL);
                        if (S.tree_sel >= wt->count) {
                            S.tree_sel = wt->count - 1;
                        }
                        project_save(S.project);
                    }
                    say("%s: %s", path, e == WT_OK ? "ok" : wt_error_text(e));
                }
            }
            S.prompt = PROMPT_NONE;
            return;
        }
        if (ch >= 32 && ch < 127 && len + 1 < sizeof S.prompt_buf) {
            S.prompt_buf[len] = (char)ch;
            S.prompt_buf[len + 1] = 0;
        }
    }
    if (hit(KEY_BACKSPACE)) {
        size_t len = strlen(S.prompt_buf);
        if (len > 0) {
            S.prompt_buf[len - 1] = 0;
        }
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        finish_prompt();
    }
}

static void go_to_error(void)
{
    if (bot.ok || bot.result.diag.file[0] == 0) {
        say("%s", tr(S_AR_NO_ERROR));
        return;
    }
    if (!open_file(bot.result.diag.file)) {
        return;
    }
    Tab *t = current_tab();
    Buffer *b = &t->ed.buf;
    int row = bot.result.diag.line - 1;
    b->row = row < 0 ? 0 : row >= buffer_line_count(b) ? buffer_line_count(b) - 1 : row;
    int col = bot.result.diag.col - 1;
    int max = buffer_line_length(b, b->row);
    b->col = col < 0 ? 0 : col > max ? max : col;
    S.ws = WS_CODE;
    char line[VM_MSG_BYTES + 96];
    vm_format_diag(&bot.result.diag, "arena", line, sizeof line);
    say("%s", line);
}

static void code_input(App *app)
{
    bool ctrl = ctrl_down();
    if (ctrl && IsKeyPressed(KEY_T)) {
        S.tree_focus = !S.tree_focus || current_tab() == NULL;
        return;
    }
    if (IsKeyPressed(KEY_F6)) {
        go_to_error();
        return;
    }
    if (ctrl && IsKeyPressed(KEY_S)) {
        save_all(false);
        return;
    }
    Worktree *wt = &S.project->wt;
    if (S.tree_focus || current_tab() == NULL) {
        S.tree_focus = true;
        if (hit(KEY_UP) && S.tree_sel > 0) {
            S.tree_sel--;
        }
        if (hit(KEY_DOWN) && S.tree_sel < wt->count - 1) {
            S.tree_sel++;
        }
        bool valid = S.tree_sel >= 0 && S.tree_sel < wt->count;
        if (IsKeyPressed(KEY_ENTER) && valid && !wt->nodes[S.tree_sel].is_dir) {
            open_file(wt->nodes[S.tree_sel].path);
        }
        if (IsKeyPressed(KEY_N)) {
            start_prompt(PROMPT_NEW_FILE, "");
        } else if (IsKeyPressed(KEY_D)) {
            start_prompt(PROMPT_NEW_DIR, "");
        } else if (IsKeyPressed(KEY_R) && valid) {
            start_prompt(PROMPT_MOVE, wt->nodes[S.tree_sel].path);
        } else if (IsKeyPressed(KEY_DELETE) && valid) {
            start_prompt(PROMPT_DELETE, "");
        }
        /* the key that opened a prompt must not also be typed into it */
        while (GetCharPressed() != 0) {
        }
        return;
    }
    Tab *t = current_tab();
    if (ctrl && IsKeyPressed(KEY_W)) {
        close_tab(S.tab);
        return;
    }
    if (ctrl && IsKeyPressed(KEY_TAB)) {
        for (int k = 1; k <= MAX_TABS; k++) {
            int j = (S.tab + k) % MAX_TABS;
            if (S.tabs[j].open) {
                S.tab = j;
                break;
            }
        }
        return;
    }
    if (ctrl && IsKeyPressed(KEY_F)) {
        start_prompt(PROMPT_FIND, S.find_text);
        while (GetCharPressed() != 0) {
        }
        return;
    }
    if (ctrl && IsKeyPressed(KEY_G)) {
        find_next();
        return;
    }
    int rows = SCREEN_ROWS - 2 - 7 - 1;
    if (hit(KEY_PAGE_UP)) {
        editor_view_page(&t->ed, rows, -1);
    }
    if (hit(KEY_PAGE_DOWN)) {
        editor_view_page(&t->ed, rows, 1);
    }
    editor_view_input(&t->ed, app);
}

/* --- input: operations ------------------------------------------------------- */

static void ops_input(App *app)
{
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        if (S.mode == MODE_MANUAL) {
            play_turn(app);
        } else {
            S.running = !S.running && S.arena.outcome == OUTCOME_RUNNING;
            S.clock = 0.0;
        }
    }
    if (IsKeyPressed(KEY_M)) {
        S.mode = (Autonomy)((S.mode + 1) % MODE_COUNT);
        S.running = false;
    }
    if (IsKeyPressed(KEY_V)) {
        S.view = (BoardView)((S.view + 1) % VIEW_COUNT);
    }
    if (IsKeyPressed(KEY_R)) {
        restart(S.seed);
        say(tr(S_AR_RESTARTED), S.seed);
    }
    if (IsKeyPressed(KEY_N)) {
        restart(S.seed + 1);
        say(tr(S_AR_RESTARTED), S.seed);
    }
    int ch;
    while ((ch = GetCharPressed()) != 0) {
        if (ch == '+' || ch == '=') {
            S.speed = S.speed + 1 < SPEED_COUNT ? S.speed + 1 : S.speed;
        } else if (ch == '-') {
            S.speed = S.speed > 0 ? S.speed - 1 : 0;
        }
    }
    if (hit(KEY_LEFT) && S.cur_x > 0) S.cur_x--;
    if (hit(KEY_RIGHT) && S.cur_x < S.arena.w - 1) S.cur_x++;
    if (hit(KEY_UP) && S.cur_y > 0) S.cur_y--;
    if (hit(KEY_DOWN) && S.cur_y < S.arena.h - 1) S.cur_y++;
    int shown = S.past_count < HISTORY_EVENTS ? S.past_count : HISTORY_EVENTS;
    if (hit(KEY_PAGE_UP)) S.log_scroll = S.log_scroll + 8 < shown ? S.log_scroll + 8 : (shown > 0 ? shown - 1 : 0);
    if (hit(KEY_PAGE_DOWN)) S.log_scroll = S.log_scroll > 8 ? S.log_scroll - 8 : 0;
}

void arena_update(App *app, double dt)
{
    if (!S.ready) {
        app->next_scene = SCENE_DESK;
        return;
    }
    bool ctrl = ctrl_down();
    if (S.prompt != PROMPT_NONE) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            S.prompt = PROMPT_NONE;
        } else {
            prompt_input();
        }
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        save_all(true);
        app->next_scene = SCENE_DESK;
        return;
    }
    if (!ctrl) {
        if (IsKeyPressed(KEY_F1)) S.ws = WS_OPS;
        if (IsKeyPressed(KEY_F2)) S.ws = WS_CODE;
        if (IsKeyPressed(KEY_F3)) S.ws = WS_DIAG;
        if (IsKeyPressed(KEY_F4)) S.ws = WS_DOCS;
    }
    if (IsKeyPressed(KEY_F5)) {
        build();
        beeper_play(&app->beeper, bot.ok ? BEEP_TICK : BEEP_FAULT);
    }
    switch (S.ws) {
    case WS_OPS:
        ops_input(app);
        break;
    case WS_CODE:
        code_input(app);
        break;
    case WS_DIAG: {
        int colony[ARENA_MAX_UNITS];
        int n = 0;
        for (int i = 0; i < S.arena.unit_count; i++) {
            if (S.arena.units[i].side == SIDE_COLONY) colony[n++] = i;
        }
        int at = 0;
        for (int k = 0; k < n; k++) if (colony[k] == S.diag_unit) at = k;
        if (hit(KEY_UP) && at > 0) at--;
        if (hit(KEY_DOWN) && at < n - 1) at++;
        S.diag_unit = n > 0 ? colony[at] : 0;
        while (GetCharPressed() != 0) {
        }
        break;
    }
    case WS_DOCS:
        if (hit(KEY_UP) && S.doc_page > 0) { S.doc_page--; S.doc_scroll = 0; }
        if (hit(KEY_DOWN) && S.doc_page < arena_doc_count() - 1) { S.doc_page++; S.doc_scroll = 0; }
        if (hit(KEY_PAGE_DOWN)) S.doc_scroll += 10;
        if (hit(KEY_PAGE_UP)) S.doc_scroll = S.doc_scroll > 10 ? S.doc_scroll - 10 : 0;
        while (GetCharPressed() != 0) {
        }
        break;
    }

    /* the match keeps going whatever workspace is open */
    if (S.running) {
        S.clock += dt;
        double interval = 1.0 / speeds[S.speed];
        for (int k = 0; k < 8 && S.running && S.clock >= interval; k++) {
            S.clock -= interval;
            play_turn(app);
        }
    }
    S.autosave += dt;
    if (S.autosave >= AUTOSAVE_SECONDS) {
        S.autosave = 0.0;
        for (int i = 0; i < MAX_TABS; i++) {
            if (S.tabs[i].open && S.tabs[i].ed.buf.dirty) {
                save_all(true);
                break;
            }
        }
    }
}

/* --- drawing: shared ---------------------------------------------------------- */

static const Style *styles(void)
{
    static Style st[8];
    st[0] = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE); /* frame */
    st[1] = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);   /* text */
    st[2] = style_of(PAL_DIM, PAL_BG, ATTR_NONE);      /* dim */
    st[3] = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);    /* warm */
    st[4] = style_of(PAL_FAULT, PAL_BG, ATTR_NONE);    /* fault */
    st[5] = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE); /* bar */
    st[6] = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE); /* bar dim */
    st[7] = style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE);   /* selected */
    return st;
}

enum { ST_FRAME, ST_TEXT, ST_DIM, ST_WARM, ST_FAULT, ST_BAR, ST_BAR_DIM, ST_SEL };

static void draw_bars(Grid *g)
{
    const Style *st = styles();
    grid_hline(g, 0, 0, SCREEN_COLS, ' ', st[ST_BAR]);
    int x = 1 + grid_print(g, 1, 0, tr(S_AR_TITLE), st[ST_BAR]) + 2;
    const StrId names[] = {S_AR_WS_OPS, S_AR_WS_CODE, S_AR_WS_DIAG, S_AR_WS_DOCS};
    for (int i = 0; i < 4; i++) {
        Style s = (int)S.ws == i ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : st[ST_BAR_DIM];
        grid_print(g, x, 0, " ", s);
        x += 1 + grid_print(g, x + 1, 0, tr(names[i]), s);
        grid_print(g, x, 0, " ", s);
        x += 2;
    }
    grid_print_n(g, 1, SCREEN_ROWS - 2, S.status, SCREEN_COLS - 2, st[ST_WARM]);
    grid_hline(g, 0, SCREEN_ROWS - 1, SCREEN_COLS, ' ', st[ST_BAR_DIM]);
    StrId help = S.ws == WS_OPS ? S_AR_HELP_OPS
               : S.ws == WS_CODE ? (S.tree_focus || current_tab() == NULL ? S_AR_HELP_TREE : S_AR_HELP_CODE)
               : S.ws == WS_DIAG ? S_AR_HELP_DIAG
                                 : S_AR_HELP_DOCS;
    grid_print_n(g, 1, SCREEN_ROWS - 1, tr(help), SCREEN_COLS - 2, st[ST_BAR_DIM]);
}

/* --- drawing: operations ------------------------------------------------------- */

enum { BOARD_X = 0, BOARD_Y = 1, BOARD_W = 29, BOARD_H = 15, SIDE_X = 29, SIDE_W = 71 };

static void unit_label(const Unit *u, char *out, size_t size)
{
    snprintf(out, size, tr(u->side == SIDE_COLONY ? S_UNIT_RAT : S_UNIT_BUG), u->id);
}

/* Two characters per cell keep the board square-ish. */
static void draw_cell(Grid *g, int sx, int sy, int x, int y, bool cursor)
{
    const Arena *a = &S.arena;
    uint32_t c1 = ' ';
    uint32_t c2 = ' ';
    PaletteIndex fg = PAL_DIM;
    int u = arena_unit_at(a, x, y);
    bool visible = a->visible[y][x];
    if (S.view == VIEW_API) {
        char num[16];
        int v = a->seen[y][x];
        snprintf(num, sizeof num, "%2d", v);
        c1 = (uint32_t)(unsigned char)num[0];
        c2 = (uint32_t)(unsigned char)num[1];
        fg = v == TILE_UNKNOWN ? PAL_DIM : v == TILE_WALL ? PAL_PHOSPHOR : v == TILE_FLOOR ? PAL_DIM : PAL_AMBER;
    } else if (!a->known[y][x]) {
        c1 = c2 = 0x2591;
        fg = PAL_CIRCUIT;
    } else {
        switch (a->tile[y][x]) {
        case TILE_WALL:
            c1 = c2 = 0x2593;
            fg = PAL_PHOSPHOR;
            break;
        case TILE_CRUMBS:
            c1 = 0x2666;
            c2 = S.view == VIEW_RESOURCES ? (uint32_t)('0' + (a->amount[y][x] % 10)) : ' ';
            fg = PAL_AMBER;
            break;
        case TILE_NEST:
            c1 = 0x2302;
            c2 = S.view == VIEW_RESOURCES ? (uint32_t)('0' + (a->stored % 10)) : 0x2302;
            fg = PAL_SIGNAL;
            break;
        default:
            c1 = 0xB7;
            fg = visible ? PAL_PHOSPHOR : PAL_DIM;
            break;
        }
        if (u >= 0 && (visible || a->units[u].side == SIDE_COLONY)) {
            const Unit *un = &a->units[u];
            if (un->side == SIDE_COLONY) {
                c1 = 'r';
                c2 = (uint32_t)('0' + un->id % 10);
                fg = PAL_SIGNAL;
            } else {
                c1 = 0x0436;
                c2 = ' ';
                fg = PAL_FAULT;
            }
        }
    }
    Style s = style_of(fg, cursor ? PAL_CIRCUIT : PAL_BG, ATTR_NONE);
    grid_put(g, sx, sy, c1, s);
    grid_put(g, sx + 1, sy, c2, s);
}

static void draw_board(Grid *g)
{
    const Style *st = styles();
    const StrId views[] = {S_AR_VIEW_MAP, S_AR_VIEW_API, S_AR_VIEW_RES};
    char title[96];
    snprintf(title, sizeof title, tr(S_AR_WIN_BOARD), tr(views[S.view]));
    grid_window(g, BOARD_X, BOARD_Y, BOARD_W, BOARD_H, title, BOX_SINGLE, st[ST_FRAME]);
    int cols = (BOARD_W - 2 - 3) / 2;
    int rows = BOARD_H - 3;
    int ox = S.cur_x >= cols ? S.cur_x - cols + 1 : 0;
    int oy = S.cur_y >= rows ? S.cur_y - rows + 1 : 0;
    for (int x = 0; x < cols && ox + x < S.arena.w; x++) {
        char n[16];
        snprintf(n, sizeof n, "%d", (ox + x) % 10);  /* one digit per column keeps them apart */
        grid_print(g, BOARD_X + 4 + x * 2, BOARD_Y + 1, n, (ox + x) == S.cur_x ? st[ST_TEXT] : st[ST_DIM]);
    }
    for (int y = 0; y < rows && oy + y < S.arena.h; y++) {
        char n[16];
        snprintf(n, sizeof n, "%2d", oy + y);
        grid_print(g, BOARD_X + 1, BOARD_Y + 2 + y, n, (oy + y) == S.cur_y ? st[ST_TEXT] : st[ST_DIM]);
        for (int x = 0; x < cols && ox + x < S.arena.w; x++) {
            draw_cell(g, BOARD_X + 4 + x * 2, BOARD_Y + 2 + y, ox + x, oy + y,
                      ox + x == S.cur_x && oy + y == S.cur_y);
        }
    }
}

static void draw_cell_info(Grid *g)
{
    const Style *st = styles();
    const Arena *a = &S.arena;
    int y0 = BOARD_Y + BOARD_H;
    grid_window(g, BOARD_X, y0, BOARD_W, 6, tr(S_AR_WIN_CELL), BOX_SINGLE, st[ST_FRAME]);
    int x = S.cur_x;
    int y = S.cur_y;
    char line[128];
    snprintf(line, sizeof line, tr(S_AR_CELL_POS), x, y, x, y, a->seen[y][x]);
    grid_print_n(g, BOARD_X + 2, y0 + 1, line, BOARD_W - 4, st[ST_TEXT]);
    if (!a->known[y][x]) {
        snprintf(line, sizeof line, "%s", tr(S_AR_TILE_UNKNOWN));
    } else {
        switch (a->tile[y][x]) {
        case TILE_WALL: snprintf(line, sizeof line, "%s", tr(S_AR_TILE_WALL)); break;
        case TILE_CRUMBS: snprintf(line, sizeof line, tr(S_AR_TILE_CRUMBS), a->amount[y][x]); break;
        case TILE_NEST: snprintf(line, sizeof line, tr(S_AR_TILE_NEST), a->stored); break;
        default: snprintf(line, sizeof line, "%s", tr(S_AR_TILE_FLOOR)); break;
        }
    }
    grid_print_n(g, BOARD_X + 2, y0 + 2, line, BOARD_W - 4, st[ST_WARM]);
    int u = arena_unit_at(a, x, y);
    if (u >= 0 && (a->visible[y][x] || a->units[u].side == SIDE_COLONY)) {
        const Unit *un = &a->units[u];
        char name[32];
        unit_label(un, name, sizeof name);
        snprintf(line, sizeof line, tr(S_AR_UNIT_LINE), name, un->hp, un->max_hp, un->cargo, un->cargo_max);
        grid_print_wrapped(g, BOARD_X + 2, y0 + 3, BOARD_W - 4, 2, line, st[ST_TEXT]);
    } else {
        grid_print_wrapped(g, BOARD_X + 2, y0 + 3, BOARD_W - 4, 2, tr(a->visible[y][x] ? S_AR_NOBODY : S_AR_HIDDEN), st[ST_DIM]);
    }
}

static void draw_control(Grid *g)
{
    const Style *st = styles();
    int y0 = BOARD_Y + BOARD_H + 6;
    int h = SCREEN_ROWS - 2 - y0;
    grid_window(g, BOARD_X, y0, BOARD_W, h, tr(S_AR_WIN_CONTROL), BOX_SINGLE, st[ST_FRAME]);
    const StrId modes[] = {S_AR_MODE_MANUAL, S_AR_MODE_SEMI, S_AR_MODE_AUTO};
    int y = y0 + 1;
    y += grid_print_wrapped(g, BOARD_X + 2, y, BOARD_W - 4, 2, tr(modes[S.mode]), st[ST_TEXT]);
    char line[128];
    snprintf(line, sizeof line, tr(S.running ? S_AR_RUNNING : S_AR_PAUSED), speeds[S.speed]);
    grid_print_n(g, BOARD_X + 2, y++, line, BOARD_W - 4, S.running ? st[ST_WARM] : st[ST_DIM]);
    if (bot.ok) {
        snprintf(line, sizeof line, tr(S_AR_BUILD_SHORT), S.build_number, bot.result.warning_count);
        grid_print_n(g, BOARD_X + 2, y++, line, BOARD_W - 4, bot.result.warning_count > 0 ? st[ST_WARM] : st[ST_DIM]);
    } else {
        grid_print_n(g, BOARD_X + 2, y++, tr(S.build_number == 0 ? S_AR_BUILD_NONE : S_AR_BUILD_FAIL),
                     BOARD_W - 4, S.build_number == 0 ? st[ST_DIM] : st[ST_FAULT]);
    }
    snprintf(line, sizeof line, "seed %u", S.seed);
    if (y < y0 + h - 1) {
        grid_print_n(g, BOARD_X + 2, y, line, BOARD_W - 4, st[ST_DIM]);
    }
}

static void draw_colony(Grid *g)
{
    const Style *st = styles();
    int h = 9;
    char title[120];
    snprintf(title, sizeof title, tr(S_AR_WIN_COLONY), S.arena.turn, S.arena.max_turns, S.arena.stored, S.arena.goal,
             arena_colony_alive(&S.arena));
    grid_window(g, SIDE_X, BOARD_Y, SIDE_W, h, title, BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, SIDE_X + 2, BOARD_Y + 1, tr(S_AR_COL_HEADER), SIDE_W - 4, st[ST_DIM]);
    int y = BOARD_Y + 2;
    for (int i = 0; i < S.arena.unit_count && y < BOARD_Y + h - 1; i++) {
        const Unit *u = &S.arena.units[i];
        if (u->side != SIDE_COLONY) {
            continue;
        }
        const BotReport *r = &S.reports[i];
        char act[48];
        if (!u->alive) {
            snprintf(act, sizeof act, "%s", tr(S_AR_FALLEN));
        } else if (r->failed) {
            snprintf(act, sizeof act, tr(S_AR_ERR_AT), r->error.line);
        } else if (r->intent.kind == ACT_NONE) {
            snprintf(act, sizeof act, "-");
        } else {
            snprintf(act, sizeof act, "%s(%s) l.%d", action_name(r->intent.kind), dir_name(r->intent.dir), r->intent.line);
        }
        char line[160];
        snprintf(line, sizeof line, "r%-5d %d/%-3d %d/%-4d (%2d,%2d)  %-18s %5d", u->id, u->hp, u->max_hp, u->cargo,
                 u->cargo_max, u->x, u->y, act, r->steps);
        Style s = !u->alive ? st[ST_DIM] : r->failed ? st[ST_FAULT] : st[ST_TEXT];
        grid_print_n(g, SIDE_X + 2, y++, line, SIDE_W - 4, s);
    }
}

static void draw_events(Grid *g)
{
    const Style *st = styles();
    int y0 = BOARD_Y + 9;
    int h = SCREEN_ROWS - 2 - y0;
    grid_window(g, SIDE_X, y0, SIDE_W, h, tr(S_AR_WIN_EVENTS), BOX_SINGLE, st[ST_FRAME]);
    int rows = h - 2;
    int kept = S.past_count < HISTORY_EVENTS ? S.past_count : HISTORY_EVENTS;
    /* newest at the bottom; PgUp scrolls back */
    int last = kept - 1 - S.log_scroll;
    int first = last - rows + 1;
    if (first < 0) {
        first = 0;
    }
    int y = y0 + 1;
    for (int k = first; k <= last; k++) {
        int idx = (S.past_count - kept + k) % HISTORY_EVENTS;
        const PastEvent *p = &S.past[idx];
        char text[220];
        char line[240];
        arena_event_text(&S.arena, &p->ev, text, sizeof text);
        snprintf(line, sizeof line, "%3d %s", p->turn, text);
        EventKind kind = p->ev.kind;
        Style s = kind == EV_INVALID || kind == EV_SCRIPT_ERROR || kind == EV_DIED || kind == EV_BITE ? st[ST_FAULT]
                : kind == EV_DELIVERED || kind == EV_OUTCOME ? st[ST_WARM]
                : kind == EV_MOVED ? st[ST_DIM]
                                   : st[ST_TEXT];
        grid_print_n(g, SIDE_X + 2, y++, line, SIDE_W - 4, s);
    }
}

static void draw_ops(Grid *g)
{
    draw_board(g);
    draw_cell_info(g);
    draw_control(g);
    draw_colony(g);
    draw_events(g);
}

/* --- drawing: worktree --------------------------------------------------------- */

enum { TREE_W = 26, BUILD_H = 7 };

static void draw_tree(Grid *g)
{
    const Style *st = styles();
    int h = SCREEN_ROWS - 2 - 1;
    Style frame = S.tree_focus ? st[ST_FRAME] : st[ST_DIM];
    grid_window(g, 0, 1, TREE_W, h, tr(S_AR_WIN_TREE), BOX_SINGLE, frame);
    const Worktree *wt = &S.project->wt;
    int rows = h - 2;
    int top = S.tree_sel >= rows ? S.tree_sel - rows + 1 : 0;
    for (int i = top; i < wt->count && i - top < rows; i++) {
        const WtNode *n = &wt->nodes[i];
        char line[80];
        int depth = wt_depth(n->path);
        snprintf(line, sizeof line, "%*s%s%s", depth * 2, "", wt_basename(n->path), n->is_dir ? "/" : "");
        bool open = find_tab(n->path) >= 0;
        Style s = i == S.tree_sel && S.tree_focus ? st[ST_SEL]
                : n->is_dir ? st[ST_WARM]
                : open ? st[ST_TEXT]
                       : st[ST_FRAME];
        grid_print_n(g, 2, 2 + (i - top), line, TREE_W - 4, s);
    }
    char usage[48];
    snprintf(usage, sizeof usage, "%d/%d · %zuK", wt->count, WT_MAX_NODES, (wt->total + 1023) / 1024);
    grid_print_n(g, 2, h, usage, TREE_W - 4, st[ST_DIM]);
}

static void draw_build(Grid *g, int x, int y, int w, int h)
{
    const Style *st = styles();
    grid_window(g, x, y, w, h, tr(S_AR_WIN_BUILD), BOX_SINGLE, st[ST_DIM]);
    int row = y + 1;
    char line[VM_MSG_BYTES + 96];
    if (S.build_number == 0) {
        grid_print_n(g, x + 2, row, tr(S_AR_BUILD_NONE), w - 4, st[ST_DIM]);
        return;
    }
    if (!bot.ok) {
        vm_format_diag(&bot.result.diag, "arena", line, sizeof line);
        row += grid_print_wrapped(g, x + 2, row, w - 4, 2, line, st[ST_FAULT]);
    } else {
        snprintf(line, sizeof line, tr(S_AR_BUILD_OK), S.build_number, bot.file_count, bot.result.warning_count);
        row += grid_print_wrapped(g, x + 2, row, w - 4, 2, line, st[ST_TEXT]);
    }
    for (int i = 0; i < bot.result.warning_count && row < y + h - 1; i++) {
        vm_format_warning(&bot.result.warnings[i], "arena", line, sizeof line);
        grid_print_n(g, x + 2, row++, line, w - 4, st[ST_WARM]);
    }
}

static void draw_code(Grid *g)
{
    const Style *st = styles();
    draw_tree(g);
    int x = TREE_W;
    int w = SCREEN_COLS - TREE_W;
    /* tabs */
    int tx = x + 1;
    for (int i = 0; i < MAX_TABS; i++) {
        if (!S.tabs[i].open) {
            continue;
        }
        char label[WT_PATH_BYTES + 4];
        snprintf(label, sizeof label, " %s%s ", wt_basename(S.tabs[i].path), S.tabs[i].ed.buf.dirty ? "*" : "");
        Style s = i == S.tab ? st[ST_SEL] : st[ST_DIM];
        tx += grid_print(g, tx, 1, label, s) + 1;
    }
    int ey = 2;
    int eh = SCREEN_ROWS - 2 - ey - BUILD_H;
    Tab *t = current_tab();
    if (t != NULL) {
        char title[WT_PATH_BYTES + 8];
        snprintf(title, sizeof title, "%s%s", t->path, t->ed.buf.dirty ? " *" : "");
        editor_view_follow(&t->ed, eh - 2, w - 2 - EDITOR_GUTTER);
        editor_view_draw(&t->ed, g, x, ey, w, eh, title, !S.tree_focus, api_words, api_word_count);
    } else {
        grid_window(g, x, ey, w, eh, "", BOX_SINGLE, st[ST_DIM]);
        grid_print_n(g, x + 2, ey + 1, tr(S_AR_NO_FILE), w - 4, st[ST_DIM]);
    }
    draw_build(g, x, ey + eh, w, BUILD_H);
}

/* --- drawing: diagnostics ------------------------------------------------------- */

static void draw_diag(Grid *g)
{
    const Style *st = styles();
    const Arena *a = &S.arena;
    /* rats */
    int lw = 30;
    grid_window(g, 0, 1, lw, 10, tr(S_AR_WIN_UNITS), BOX_SINGLE, st[ST_FRAME]);
    int y = 2;
    for (int i = 0; i < a->unit_count && y < 10; i++) {
        const Unit *u = &a->units[i];
        if (u->side != SIDE_COLONY) {
            continue;
        }
        char line[64];
        char state[32];
        snprintf(state, sizeof state, "%s", !u->alive ? tr(S_AR_FALLEN) : S.reports[i].failed ? tr(S_AR_ERR) : "ok");
        snprintf(line, sizeof line, tr(S_AR_DIAG_ROW), u->id, state, S.reports[i].steps);
        Style s = i == S.diag_unit ? st[ST_SEL] : S.reports[i].failed ? st[ST_FAULT] : st[ST_TEXT];
        grid_print_n(g, 2, y++, line, lw - 4, s);
    }

    /* the chosen rat's last turn */
    int dx = lw;
    int dw = SCREEN_COLS - lw;
    char title[48];
    const Unit *u = S.diag_unit < a->unit_count ? &a->units[S.diag_unit] : NULL;
    snprintf(title, sizeof title, tr(S_AR_WIN_DETAIL), u != NULL ? u->id : 0);
    grid_window(g, dx, 1, dw, 17, title, BOX_SINGLE, st[ST_FRAME]);
    if (u != NULL) {
        const BotReport *r = &S.reports[S.diag_unit];
        char line[400];
        y = 2;
        snprintf(line, sizeof line, tr(S_AR_D_CALLED), r->called[0] != 0 ? r->called : "-");
        grid_print_n(g, dx + 2, y++, line, dw - 4, st[ST_TEXT]);
        snprintf(line, sizeof line, tr(S_AR_D_STEPS), r->steps, BOT_STEP_BUDGET);
        grid_print_n(g, dx + 2, y++, line, dw - 4, r->steps > BOT_STEP_BUDGET / 2 ? st[ST_WARM] : st[ST_TEXT]);
        if (r->intent.kind != ACT_NONE) {
            char act[48];
            snprintf(act, sizeof act, "%s(%s)", action_name(r->intent.kind), dir_name(r->intent.dir));
            snprintf(line, sizeof line, tr(S_AR_D_INTENT), act, r->intent.line);
        } else {
            snprintf(line, sizeof line, "%s", tr(S_AR_D_NO_INTENT));
        }
        grid_print_n(g, dx + 2, y++, line, dw - 4, st[ST_TEXT]);
        if (r->ignored > 0) {
            snprintf(line, sizeof line, tr(S_AR_D_IGNORED), r->ignored, r->ignored_line);
            y += grid_print_wrapped(g, dx + 2, y, dw - 4, 2, line, st[ST_WARM]);
        }
        if (r->failed) {
            vm_format_diag(&r->error, "bot.c", line, sizeof line);
            y += grid_print_wrapped(g, dx + 2, y, dw - 4, 2, line, st[ST_FAULT]);
        }
        snprintf(line, sizeof line, tr(S_AR_D_TOTALS), u->gathered, u->delivered, u->invalid, u->blocked, u->damage_taken);
        grid_print_n(g, dx + 2, y++, line, dw - 4, st[ST_DIM]);
        grid_print_n(g, dx + 2, y++, tr(S_AR_D_MEMORY), dw - 4, st[ST_DIM]);
        char mem[160] = "";
        for (int k = 0; k < ARENA_MEMORY; k++) {
            char item[24];
            snprintf(item, sizeof item, "[%d]=%d  ", k, u->memory[k]);
            strncat(mem, item, sizeof mem - strlen(mem) - 1);
        }
        grid_print_n(g, dx + 2, y++, mem, dw - 4, st[ST_TEXT]);
        grid_print_n(g, dx + 2, y++, tr(S_AR_D_OUTPUT), dw - 4, st[ST_DIM]);
        grid_print_wrapped(g, dx + 2, y, dw - 4, 1 + 16 - y, r->output[0] != 0 ? r->output : "-", st[ST_TEXT]);
    }

    /* the build */
    draw_build(g, 0, 11, lw, 7);

    /* before and after, side by side in columns */
    int my = 18;
    int mw = 58;
    grid_window(g, 0, my, mw, SCREEN_ROWS - 2 - my, tr(S_AR_WIN_MATCH), BOX_SINGLE, st[ST_FRAME]);
    MatchSummary now = summarize();
    char line[200];
    grid_print_n(g, 2, my + 1, tr(S_AR_D_TABLE), mw - 4, st[ST_DIM]);
    snprintf(line, sizeof line, "%-10s %6d %6d %6d %8d %8d", tr(S_AR_D_THIS), now.build, now.turn, now.stored, now.steps,
             now.refused);
    grid_print_n(g, 2, my + 2, line, mw - 4, st[ST_TEXT]);
    if (S.previous.valid) {
        snprintf(line, sizeof line, "%-10s %6d %6d %6d %8d %8d", tr(S_AR_D_BEFORE), S.previous.build, S.previous.turn,
                 S.previous.stored, S.previous.steps, S.previous.refused);
        grid_print_n(g, 2, my + 3, line, mw - 4, st[ST_DIM]);
    } else {
        grid_print_wrapped(g, 2, my + 3, mw - 4, 3, tr(S_AR_D_NO_BEFORE), st[ST_DIM]);
    }

    /* the last turns */
    int hx = mw;
    int hw = SCREEN_COLS - hx;
    int hh = SCREEN_ROWS - 2 - my;
    grid_window(g, hx, my, hw, hh, tr(S_AR_WIN_HISTORY), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, hx + 2, my + 1, tr(S_AR_D_HIST_HEAD), hw - 4, st[ST_DIM]);
    int rows = hh - 4;
    grid_print_n(g, hx + 2, my + hh - 2, tr(S_AR_D_LEGEND), hw - 4, st[ST_DIM]);
    int kept = S.turn_count < HISTORY_TURNS ? S.turn_count : HISTORY_TURNS;
    int first = kept > rows ? kept - rows : 0;
    y = my + 2;
    for (int k = first; k < kept; k++) {
        const TurnSummary *t = &S.turns[(S.turn_count - kept + k) % HISTORY_TURNS];
        char flags[8] = "";
        const char marks[] = "mirXdbF";
        for (int b = 0; b < 7; b++) {
            if (t->triggers & (1u << b)) {
                size_t n = strlen(flags);
                flags[n] = marks[b];
                flags[n + 1] = 0;
            }
        }
        snprintf(line, sizeof line, "%5d %5d %7d %6d %s", t->turn, t->stored, t->events, t->steps, flags);
        grid_print_n(g, hx + 2, y++, line, hw - 4, (t->triggers & (STOP_ERROR | STOP_DAMAGE)) ? st[ST_WARM] : st[ST_TEXT]);
    }
}

/* --- drawing: docs --------------------------------------------------------------- */

static void draw_docs(Grid *g)
{
    const Style *st = styles();
    int lw = 34;
    grid_window(g, 0, 1, lw, SCREEN_ROWS - 3, tr(S_AR_WIN_DOCS), BOX_SINGLE, st[ST_FRAME]);
    for (int i = 0; i < arena_doc_count(); i++) {
        grid_print_n(g, 2, 2 + i, arena_doc_title(i), lw - 4, i == S.doc_page ? st[ST_SEL] : st[ST_TEXT]);
    }
    grid_window(g, lw, 1, SCREEN_COLS - lw, SCREEN_ROWS - 3, arena_doc_title(S.doc_page), BOX_SINGLE, st[ST_FRAME]);
    /* scroll by skipping whole wrapped lines: draw into a tall scratch area */
    static Grid scratch;
    if (scratch.cells == NULL && !grid_init(&scratch, SCREEN_COLS, 120)) {
        return;
    }
    grid_clear(&scratch, st[ST_TEXT]);
    int used = grid_print_wrapped(&scratch, 0, 0, SCREEN_COLS - lw - 4, 120, arena_doc_body(S.doc_page), st[ST_TEXT]);
    int rows = SCREEN_ROWS - 5;
    if (S.doc_scroll > used - rows) {
        S.doc_scroll = used - rows > 0 ? used - rows : 0;
    }
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < SCREEN_COLS - lw - 4; c++) {
            const Cell *cell = grid_at_const(&scratch, c, r + S.doc_scroll);
            if (cell != NULL) {
                grid_put(g, lw + 2 + c, 2 + r, cell->cp, cell->style);
            }
        }
    }
}

/* --- drawing ------------------------------------------------------------------------ */

static void draw_prompt(Grid *g)
{
    if (S.prompt == PROMPT_NONE) {
        return;
    }
    const Style *st = styles();
    char line[160];
    if (S.prompt == PROMPT_DELETE) {
        const Worktree *wt = &S.project->wt;
        const char *path = S.tree_sel >= 0 && S.tree_sel < wt->count ? wt->nodes[S.tree_sel].path : "";
        snprintf(line, sizeof line, tr(S_AR_CONFIRM_DELETE), path);
    } else {
        StrId label = S.prompt == PROMPT_NEW_FILE ? S_AR_PROMPT_NEW_FILE
                    : S.prompt == PROMPT_NEW_DIR ? S_AR_PROMPT_NEW_DIR
                    : S.prompt == PROMPT_MOVE ? S_AR_PROMPT_MOVE
                                              : S_AR_PROMPT_FIND;
        snprintf(line, sizeof line, "%s%s", tr(label), S.prompt_buf);
    }
    grid_hline(g, 0, SCREEN_ROWS - 2, SCREEN_COLS, ' ', st[ST_SEL]);
    int n = grid_print_n(g, 1, SCREEN_ROWS - 2, line, SCREEN_COLS - 3, st[ST_SEL]);
    if (S.prompt != PROMPT_DELETE) {
        grid_put(g, 1 + n, SCREEN_ROWS - 2, 0x2588, style_of(PAL_BG, PAL_SIGNAL, ATTR_BLINK));
    }
}

void arena_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, styles()[ST_FRAME]);
    if (!S.ready) {
        return;
    }
    switch (S.ws) {
    case WS_OPS: draw_ops(g); break;
    case WS_CODE: draw_code(g); break;
    case WS_DIAG: draw_diag(g); break;
    case WS_DOCS: draw_docs(g); break;
    }
    draw_bars(g);
    draw_prompt(g);
}
