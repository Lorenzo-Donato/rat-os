/* The file viewer over the Arena: reads one file of the game. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/keys.h"
#include "arena/fields.h"
#include "arena/match_save.h"
#include "arena/scenarios.h"
#include "core/battles.h"
#include "core/files.h"
#include "core/i18n.h"
#include "core/play_clock.h"
#include "core/saves.h"
#include "core/story.h"
#include "scenes/arena/board.h"
#include "scenes/arena/code.h"
#include "scenes/arena/docs.h"
#include "scenes/arena/draft.h"
#include "scenes/arena/monitor.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/scene_parts.h"
#include "scenes/arena/setup.h"
#include "scenes/arena/ui.h"
#include "scenes/game.h"
#include "scenes/scenes.h"

Viewer *arena_viewer;

void viewer_close(void)
{
    free(arena_viewer);
    arena_viewer = NULL;
}

static bool read_viewer(void *ctx, char *text)
{
    Viewer *v = ctx;
    if (strncmp(text, "#sealed\n", 8)) return false;
    char *end = strstr(text, "\nend ");
    if (!end) return false;
    end[1] = 0;
    return match_import(&v->record, text + 8) && v->record.arena.outcome != OUTCOME_RUNNING;
}

void viewer_load(void)
{
    enum { CAP = 4 * 1024 * 1024 };
    char path[SAVE_PATH_BYTES];
    char *data = malloc(CAP);
    Viewer *v = calloc(1, sizeof *v);
    bool ok = v && data && save_file_path("replay.txt", path, sizeof path) &&
              file_load_record(path, data, CAP, read_viewer, v);
    free(data);
    if (!ok) {
        free(v);
        session_say(&arena_session, "%s", tr(S_IMPORT_FAIL));
        return;
    }
    arena_viewer = v;
    v->play.speed = arena_session.play.speed;
    match_state_at(&v->record, 0, &v->frame);
}

void viewer_update(double dt)
{
    if (IsKeyPressed(KEY_ESCAPE) || (key_ctrl() && IsKeyPressed(KEY_I))) {
        viewer_close();
        return;
    }
    Viewer *v = arena_viewer;
    int last = v->record.arena.turn;
    int turn = v->frame.turn;
    if (IsKeyPressed(KEY_HOME)) turn = 0;
    if (IsKeyPressed(KEY_END)) turn = last;
    turn += key_hit(KEY_RIGHT) - key_hit(KEY_LEFT) + 10 * key_page();
    if (turn != v->frame.turn) {
        v->play.running = false;
        match_state_at(&v->record, turn < 0 ? 0 : turn > last ? last : turn, &v->frame);
    }
    if (IsKeyPressed(KEY_SPACE)) {
        v->play.clock = 0;
        v->play.running = !v->play.running;
        if (v->play.running && v->frame.turn == last) match_state_at(&v->record, 0, &v->frame);
    }
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) playback_faster(&v->play);
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) playback_slower(&v->play);
    if (v->play.running) {
        int due = replay_due(&v->play.clock, dt, playback_rate(&v->play), last - v->frame.turn);
        while (due-- > 0) arena_resolve_turn(&v->frame, &v->record.inputs[v->frame.turn], &v->record.log);
        if (v->frame.turn == last) v->play.running = false;
    }
}

void viewer_draw(Grid *g)
{
    const Style *st = arena_styles();
    char title[160];
    const Arena *a = &arena_viewer->frame;
    snprintf(title, sizeof title, tr(S_IMPORT_TITLE), a->turn, arena_viewer->record.arena.turn,
             playback_rate(&arena_viewer->play), a->colony[0].stored, a->colony[1].stored);
    grid_print_n(g, 1, 0, title, SCREEN_COLS - 2, st[ST_TEXT]);
    board_draw_preview(a, g, 0, 1, SCREEN_COLS, SCREEN_ROWS - 2);
    grid_print_n(g, 1, SCREEN_ROWS - 1, tr(S_IMPORT_KEYS), SCREEN_COLS - 2, st[ST_BAR_DIM]);
}
