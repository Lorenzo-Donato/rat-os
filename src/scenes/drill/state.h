#ifndef RATOS_DRILL_STATE_H
#define RATOS_DRILL_STATE_H

#include "app/app.h"
#include "arena/drills.h"
#include "guide/live_code.h"
#include "scenes/editor_view.h"
#include "term/split.h"

/* What the files of the API training share: the exercise chosen, the
 * situation on the board and the program in the editor.
 *
 * The list and the practice are two views of one scene. Both have the
 * exercise and a situation's board on the right; on the left there is
 * the list or the editor. */

typedef enum { SHOW_TASK, SHOW_HINT, SHOW_ANSWER } DrillHelp;

typedef struct {
    bool ready;
    bool practicing;       /* the editor instead of the list */
    int at;                /* the exercise */
    DrillHelp help;        /* how much of it the player asked to see */
    int scroll;            /* of the text on the right */

    /* the board */
    DrillWorld world;
    bool after;            /* shows end, not world.arena */
    Arena end;
    ArenaLog log;
    char printed[1200];
    char facts[600];

    /* the program */
    EditorView ed;
    DrillResult result;    /* of the last check, while nothing changed since */
    bool has_result;
    bool dirty;            /* changed since it was opened */
    bool unchecked, unsaved;
    double idle;           /* seconds without typing */
    VmDiag mistake;
    bool broken;           /* the compiler found mistake at its last look */

    char status[360];
    PaletteIndex tone;
    Lang lang;             /* of the starter and the facts */
} DrillDesk;

extern DrillDesk drill_desk;

const Drill *desk_drill(void);
void desk_live(LiveCode *out, char *text, size_t size); /* the text now, for R-07 */
void desk_say(PaletteIndex tone, const char *text);

/* The panes, left and right. */
SplitRow desk_columns(const Grid *g);

/* The rows of the panes: below the title, above the message. */
enum { DESK_Y = 1, DESK_FOOT = 3 };

/* The first row of the list, and the row an exercise is on, headings
 * included. drill_of_row is -1 on a heading. */
int desk_list_rows(void);
int desk_row_of(int drill);
int desk_drill_of_row(int row);
int desk_list_first(const Grid *g);

/* The text and the board on the right, in the box (x, y, w, h). */
void desk_panel_draw(Grid *g, int x, int y, int w, int h);

/* Where the text of the panel is, to scroll it. */
bool desk_panel_text_holds(const Grid *g, int x, int y);

#endif
