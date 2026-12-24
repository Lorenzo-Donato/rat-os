#ifndef RATOS_GUIDE_PARTS_H
#define RATOS_GUIDE_PARTS_H

#include <stdbool.h>

#include "app/app.h"
#include "core/i18n.h"
#include "scenes/editor_view.h"
#include "term/split.h"
#include "term/grid.h"
#include "term/palette.h"

/* What the views of the Academy share: where it is, and the sandbox. */

/* R-07's Interactive Academy: familiarity check-in, tailored module hub,
 * illustrated interactive lessons with mini-challenges, a hands-on Text Editor
 * Sandbox (real EditorView + RatVM), and 1-key launchers for live tours. */

typedef enum { GD_CHECKIN, GD_HUB, GD_CARD, GD_SANDBOX, GD_ROUTE } GuideView;

#define SANDBOX_STEPS 5

typedef struct {
    EditorView ed;
    bool done[SANDBOX_STEPS];
    int start_lines;
    bool ran;
    bool run_ok;
    bool saw_error;
    char feedback[256];
    char output[256];
} EditorSandbox;

typedef struct {
    GuideView view;
    SceneId return_scene;
    int checkin_step;      /* 0: terminal, 1: editor, 2: programming, 3: tailored result */
    int checkin_choice;    /* 0..2 */
    int mod;               /* selected module 0..GUIDE_MODULES-1 */
    int mod_top;           /* first visible module in left list */
    int card;              /* active card within module */
    int diag_frame;        /* current animation frame of Rat Whiteboard */
    double diag_timer;     /* auto-advance timer (paused in reduce_motion) */
    int quiz_pick;         /* -1 if unanswered, else 0..2 */
    bool quiz_solved;
    unsigned visited_mask; /* modules opened this session */
} GuideState;

extern GuideState guide_state;
void guide_sandbox_reset(void);
SplitRow guide_columns(const Grid *g);
Style guide_ink(PaletteIndex color);
void guide_draw_r07(Grid *g, int x, int y, const App *app, bool excited);
void guide_checkin_input(App *app);
void guide_hub_input(App *app);
void guide_card_input(App *app);
void guide_sandbox_input(App *app);
void guide_route_begin(App *app, bool hub); /* hub: Esc goes back there */
void guide_route_input(App *app);
void guide_draw_top_bar(App *app, const char *title);
void guide_draw_bottom_bar(Grid *g, const char *help);
void guide_checkin_draw(App *app);
void guide_hub_draw(App *app);
void guide_card_draw(App *app);
void guide_sandbox_draw(App *app);
void guide_route_draw(App *app);

#endif
