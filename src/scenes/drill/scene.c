/* The API training: choosing an exercise, writing its program and having
 * it checked. The exercises and the judge are in arena/drills.h. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "arena/bot.h"
#include "core/files.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "scenes/drill/state.h"
#include "scenes/scenes.h"

#define CHECK_AFTER 0.8   /* seconds without typing */
#define SOURCE_MAX 16384  /* what S_STUDIO_TOO_BIG says */

DrillDesk drill_desk;
static char source[SOURCE_MAX];

const Drill *desk_drill(void)
{
    return drill_at(drill_desk.at);
}

void desk_say(PaletteIndex tone, const char *text)
{
    drill_desk.tone = tone;
    snprintf(drill_desk.status, sizeof drill_desk.status, "%s", text);
}

/* --- the situation ------------------------------------------------------------- */

static void show_situation(int number)
{
    drill_world(desk_drill(), (number + DRILL_CASES) % DRILL_CASES, &drill_desk.world);
    drill_facts(desk_drill(), &drill_desk.world, drill_desk.facts, sizeof drill_desk.facts);
    drill_desk.after = false;
}

static void choose(int drill)
{
    const int count = drill_count();
    drill_desk.at = drill < 0 ? 0 : drill >= count ? count - 1 : drill;
    drill_desk.help = SHOW_TASK;
    drill_desk.scroll = 0;
    show_situation(0);
}

static int left_w(const Grid *g)
{
    const SplitRow columns = desk_columns(g);
    return columns.size[0];
}

/* The next one to do, after this; the next of all when none is left. */
static int next_to_do(void)
{
    const int count = drill_count();
    for (int k = 1; k < count; k++) {
        const int i = (drill_desk.at + k) % count;
        if (!drill_solved(i)) {
            return i;
        }
    }
    return (drill_desk.at + 1) % count;
}

/* --- the program ---------------------------------------------------------------- */

/* False if it does not fit: half a program is neither saved nor run. */
static bool take_source(void)
{
    if (buffer_get_text(&drill_desk.ed.buf, source, sizeof source) < sizeof source) {
        return true;
    }
    drill_desk.unsaved = true;
    desk_say(PAL_FAULT, tr(S_STUDIO_TOO_BIG));
    return false;
}

/* Only what the player changed becomes a file. */
static bool save_program(void)
{
    char name[64];
    char path[SAVE_PATH_BYTES];
    drill_file_name(drill_desk.at, name, sizeof name);
    if (!drill_desk.practicing || !drill_desk.dirty || !save_file_path(name, path, sizeof path)) {
        return true;
    }
    if (!take_source()) {
        return false;
    }
    drill_desk.unsaved = !file_write(path, source);
    if (drill_desk.unsaved) {
        desk_say(PAL_FAULT, tr(S_STUDIO_SAVE_FAIL));
    }
    return !drill_desk.unsaved;
}

static void set_text(const char *text)
{
    EditorView *ed = &drill_desk.ed;
    buffer_set_text(&ed->buf, text);
    ed->scrolled = ed->clicked = ed->dragging = ed->suggesting = false;
    ed->top = ed->mark = ed->error = 0;
}

/* Puts the cursor where the program is written. */
static void find_place(void)
{
    static const char *const todo[LANG_COUNT] = {"escreva aqui", "write here"};
    Buffer *b = &drill_desk.ed.buf;
    for (int row = 0; row < buffer_line_count(b); row++) {
        const char *line = buffer_line(b, row);
        if (strstr(line, todo[LANG_PT]) != NULL || strstr(line, todo[LANG_EN]) != NULL) {
            buffer_move_to(b, (TextPos){row, (int)strlen(line)}, false);
            return;
        }
    }
}

static void open_program(int drill)
{
    static char starter[DRILL_CODE_BYTES];
    char name[64];
    char path[SAVE_PATH_BYTES];
    choose(drill);
    drill_starter(desk_drill(), starter, sizeof starter);
    drill_file_name(drill_desk.at, name, sizeof name);
    const bool saved = save_file_path(name, path, sizeof path) && file_read_or_backup(path, source, sizeof source);
    set_text(saved ? source : starter);
    find_place();
    drill_desk.practicing = true;
    drill_desk.dirty = drill_desk.unsaved = drill_desk.has_result = false;
    drill_desk.unchecked = true;
    drill_desk.broken = false;
    drill_desk.idle = 0.0;
    desk_say(PAL_AMBER, tr(S_DR_READY));
}

static void close_program(void)
{
    if (save_program()) {
        drill_desk.practicing = false;
        drill_desk.help = SHOW_TASK;
        drill_desk.after = false;
        drill_desk.scroll = 0;
    }
}

/* ^Z brings the program back. */
static void start_over(void)
{
    static char starter[DRILL_CODE_BYTES];
    drill_starter(desk_drill(), starter, sizeof starter);
    buffer_select_all(&drill_desk.ed.buf);
    if (buffer_insert_text(&drill_desk.ed.buf, starter)) {
        find_place();
        drill_desk.dirty = drill_desk.unchecked = true;
        drill_desk.after = drill_desk.has_result = false;
        drill_desk.ed.error = 0;
        desk_say(PAL_AMBER, tr(S_DR_RESET));
    }
}

void desk_live(LiveCode *out, char *text, size_t size)
{
    static char starter[DRILL_CODE_BYTES];
    const DrillDesk *d = &drill_desk;
    drill_starter(desk_drill(), starter, sizeof starter);
    buffer_get_text(&d->ed.buf, text, size);
    *out = (LiveCode){.text = text, .checked = !d->unchecked, .mistake = d->broken ? &d->mistake : NULL};
    out->starter[i18n_lang()] = starter;
    if (d->has_result) {
        out->proof = d->result.verdict == DRILL_PASSED ? PROOF_PASSED : PROOF_FAILED;
    }
}

/* A moment after the typing stops. */
static void check_typing(void)
{
    drill_desk.unchecked = false;
    save_program();
    if (take_source()) {
        drill_desk.broken = !drill_builds(source, &drill_desk.mistake);
        drill_desk.ed.error = drill_desk.broken ? drill_desk.mistake.line : 0;
        drill_desk.ed.related_line = drill_desk.mistake.related_line;
    }
}

/* --- F5 and F7 --------------------------------------------------------------------- */

static void tell_pass(App *app)
{
    const bool kept = drill_record(drill_desk.at);
    beeper_play(&app->beeper, BEEP_SEAL);
    char line[160];
    snprintf(line, sizeof line, tr(S_DR_PASSED), DRILL_CASES);
    desk_say(PAL_SIGNAL, !kept ? tr(S_DR_NOT_SAVED) : drill_solved_count() == drill_count() ? tr(S_DR_ALL_DONE) : line);
}

static void tell_failure(App *app, const DrillResult *r)
{
    char diag[VM_MSG_BYTES + 64];
    char line[sizeof drill_desk.status];
    vm_format_diag(&r->diag, NULL, diag, sizeof diag);
    switch (r->verdict) {
    case DRILL_BROKEN: snprintf(line, sizeof line, tr(S_DR_BROKEN), diag); break;
    case DRILL_CRASHED: snprintf(line, sizeof line, tr(S_DR_CRASHED), r->at + 1, diag); break;
    case DRILL_WRONG: snprintf(line, sizeof line, tr(S_DR_WRONG), r->at + 1, r->why); break;
    default: snprintf(line, sizeof line, "%s", r->why); break;
    }
    beeper_play(&app->beeper, BEEP_FAULT);
    desk_say(r->verdict == DRILL_UNUSED ? PAL_AMBER : PAL_FAULT, line);
    if (r->verdict == DRILL_BROKEN || r->verdict == DRILL_CRASHED) {
        drill_desk.mistake = r->diag;
        drill_desk.ed.error = r->diag.line;
    }
    if (r->verdict == DRILL_CRASHED || r->verdict == DRILL_WRONG) {
        show_situation(r->at); /* the board shows where it went wrong */
        drill_desk.scroll = 0;
    }
}

static void check_program(App *app)
{
    if (!take_source()) {
        return;
    }
    save_program();
    drill_desk.unchecked = false;
    drill_desk.ed.error = 0;
    drill_check(desk_drill(), source, &drill_desk.result);
    drill_desk.has_result = true;
    drill_desk.broken = drill_desk.result.verdict == DRILL_BROKEN;
    if (drill_desk.result.verdict == DRILL_PASSED) {
        tell_pass(app);
    } else {
        tell_failure(app, &drill_desk.result);
    }
}

static void toggle_after(App *app)
{
    if (drill_desk.after) {
        drill_desk.after = false;
        return;
    }
    if (!take_source() || !drill_play(&drill_desk.world, source, &drill_desk.end, &drill_desk.log,
                                      drill_desk.printed, sizeof drill_desk.printed)) {
        beeper_play(&app->beeper, BEEP_FAULT);
        desk_say(PAL_FAULT, tr(S_DR_NO_AFTER));
        return;
    }
    drill_desk.after = true;
    drill_desk.scroll = 0;
}

/* --- keys ----------------------------------------------------------------------------- */

static void turn_page(void)
{
    const int page = key_page();
    if (page == 0) {
        return;
    }
    if (key_shift()) {
        drill_desk.scroll += page * 5;
    } else {
        const bool after = drill_desk.after;
        show_situation(drill_desk.world.number + page);
        drill_desk.after = after && take_source() &&
                           drill_play(&drill_desk.world, source, &drill_desk.end, &drill_desk.log,
                                      drill_desk.printed, sizeof drill_desk.printed);
    }
}

static void more_help(void)
{
    if (drill_desk.help < SHOW_ANSWER) {
        drill_desk.help++;
        desk_say(PAL_AMBER, tr(drill_desk.help == SHOW_HINT ? S_DR_HINT_SHOWN : S_DR_ANSWER_SHOWN));
    } else {
        drill_desk.help = SHOW_TASK;
    }
    drill_desk.scroll = 0;
}

/* The keys that are not the editor's. False if the frame is over. */
static bool practice_commands(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE) && !editor_view_escape(&drill_desk.ed)) {
        close_program();
        return false;
    }
    if (key_run()) {
        check_program(app);
        key_discard_text();
        return false;
    }
    if (key_f(6)) {
        more_help();
    }
    if (key_f(7)) {
        toggle_after(app);
    }
    if (key_f(8)) {
        if (save_program()) {
            open_program(next_to_do());
        }
        return false;
    }
    if (key_ctrl() && IsKeyPressed(KEY_R)) {
        start_over();
        return false;
    }
    if (key_ctrl() && IsKeyPressed(KEY_S)) {
        save_program();
    }
    turn_page();
    return true;
}

static void practice_input(App *app, double dt)
{
    if (!practice_commands(app)) {
        return;
    }
    if (editor_view_input(&drill_desk.ed, app) != 0) {
        drill_desk.dirty = drill_desk.unchecked = true;
        drill_desk.after = drill_desk.has_result = false;
        drill_desk.ed.error = 0;
        drill_desk.idle = 0.0;
    }
    drill_desk.idle += dt;
    if (drill_desk.unchecked && drill_desk.idle > CHECK_AFTER) {
        check_typing();
    }
    const Grid *g = &app->grid;
    editor_view_follow(&drill_desk.ed, g->rows - DESK_Y - DESK_FOOT - 2, left_w(g) - 2 - EDITOR_GUTTER);
}

/* The first exercise of the group before or after this one's. */
static int group_step(int dir)
{
    int i = drill_desk.at;
    const DrillGroup group = desk_drill()->group;
    while (i >= 0 && i < drill_count() && drill_at(i)->group == group) {
        i += dir;
    }
    if (i < 0 || i >= drill_count()) {
        return drill_desk.at;
    }
    while (i > 0 && drill_at(i - 1)->group == drill_at(i)->group) {
        i--;
    }
    return i;
}

static void list_mouse(App *app)
{
    const Grid *g = &app->grid;
    const GridPointer *p = &app->pointer;
    if (p->x < 1 || p->x >= left_w(g) - 1 || p->y <= DESK_Y || p->y >= g->rows - DESK_FOOT - 1) {
        return;
    }
    if (p->wheel != 0.0f) {
        choose(drill_desk.at + (p->wheel < 0 ? 1 : -1));
    } else if (p->pressed) {
        const int drill = desk_drill_of_row(desk_list_first(g) + p->y - DESK_Y - 1);
        if (drill >= 0 && drill == drill_desk.at) {
            open_program(drill);
        } else if (drill >= 0) {
            choose(drill);
        }
    }
}

static void list_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        app->next_scene = SCENE_DESK;
    } else if (key_enter()) {
        open_program(drill_desk.at);
    } else if (IsKeyPressed(KEY_N) && !key_ctrl() && !key_alt()) {
        choose(next_to_do());
    } else if (key_page() != 0 && key_shift()) {
        drill_desk.scroll += key_page() * 5;
    } else if (key_page() != 0) {
        choose(group_step(key_page()));
    } else if (key_hit(KEY_UP)) {
        choose(drill_desk.at - 1);
    } else if (key_hit(KEY_DOWN)) {
        choose(drill_desk.at + 1);
    } else {
        list_mouse(app);
    }
    key_discard_text();
}

/* --- scene ------------------------------------------------------------------------------ */

void drill_enter(App *app)
{
    (void)app;
    if (!drill_desk.ready) {
        int count;
        const KnownWord *words = bot_words(&count);
        if (!editor_view_init(&drill_desk.ed, words, count)) {
            return;
        }
        drill_desk.ready = true;
        drill_desk.lang = i18n_lang();
        choose(drill_solved(0) ? next_to_do() : 0);
    }
}

void drill_open_at(App *app, int drill)
{
    drill_enter(app);
    if (drill_desk.ready) {
        drill_desk.practicing = false; /* leaving the scene saved the program */
        choose(drill);
    }
    app->next_scene = SCENE_API;
}

/* The starter and the facts follow the language, if nobody wrote yet. */
static void follow_language(void)
{
    if (drill_desk.lang == i18n_lang()) {
        return;
    }
    drill_desk.lang = i18n_lang();
    desk_say(PAL_AMBER, tr(S_DR_READY));
    if (drill_desk.practicing && !drill_desk.dirty) {
        open_program(drill_desk.at);
    }
}

void drill_update(App *app, double dt)
{
    if (!drill_desk.ready) {
        app->next_scene = SCENE_DESK;
        return;
    }
    follow_language();
    if (app->pointer.wheel != 0.0f && desk_panel_text_holds(&app->grid, app->pointer.x, app->pointer.y)) {
        drill_desk.scroll += app->pointer.wheel < 0 ? 2 : -2;
    }
    if (drill_desk.practicing) {
        practice_input(app, dt);
    } else {
        list_input(app);
    }
}

void drill_leave(App *app)
{
    (void)app;
    save_program();
}

void drill_reset(void)
{
    editor_view_free(&drill_desk.ed);
    memset(&drill_desk, 0, sizeof drill_desk);
}
