/* What a key or the radio just did, over the screen for a moment. */
#include <stdio.h>

#include "app/app.h"
#include "app/display.h"
#include "app/script.h"
#include "app/startup.h"
#include "app/window.h"
#include "core/i18n.h"
#include "raylib.h"
#include "scenes/game.h"
#include "scenes/handbook_view.h"
#include "scenes/leave_box.h"
#include "scenes/notice.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "scenes/tutorial_view.h"
#include "term/render.h"
#include "term/utf8.h"

/* A short line over the help bar, so a global key shows what it did. */
void notice_say(App *app, StrId what, bool on)
{
    snprintf(app->notice, sizeof app->notice, "%s: %s", tr(what), tr(on ? S_ON : S_OFF));
    app->notice_until = app->time + 1.6;
}

/* What a global key just did, for a moment: scripted runs keep the screen
 * deterministic, and the setting itself is what they check. */
void notice_draw(App *app)
{
    if (app->start.script != NULL || app->notice[0] == 0 || app->time > app->notice_until) {
        return;
    }
    int width = (int)utf8_length(app->notice);
    int x = (app->grid.cols - width) / 2;
    Style st = style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE);
    grid_hline(&app->grid, x - 2, app->grid.rows - 1, width + 4, ' ', st);
    grid_print(&app->grid, x, app->grid.rows - 1, app->notice, st);
}

/* Non-intrusive RAT-FM "Now Playing" toast shown when a track starts or
 * cycles. Skipped during scripted runs so automated checks stay exact. */
void notice_draw_music(App *app)
{
    if (app->start.script != NULL || !app->settings.audio || !app->settings.music ||
        app->music_toast[0] == 0 || app->time > app->music_toast_until) {
        return;
    }
    int width = (int)utf8_length(app->music_toast);
    int box_w = width + 4;
    if (box_w > app->grid.cols - 2) {
        box_w = app->grid.cols - 2;
    }
    int x = app->grid.cols - box_w - 1;
    int y = 1;
    Style pill = style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
    Style edge = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(&app->grid, x, y, box_w, ' ', pill);
    grid_put(&app->grid, x, y, 0x258c, edge);
    grid_print_n(&app->grid, x + 2, y, app->music_toast, box_w - 3, pill);
}
