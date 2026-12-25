#ifndef RATOS_STATE_H
#define RATOS_STATE_H

#include <stdbool.h>
#include <stddef.h>

#include "app/app.h"
#include "arena/breaks.h"
#include "core/farm.h"
#include "core/highlight.h"
#include "core/i18n.h"
#include "core/mission.h"
#include "guide/live_code.h"
#include "scenes/editor_view.h"
#include "term/split.h"
#include "vm/vm.h"

/* What the files of the studio's scene share: the mission open, its text and
 * its report. */

/* RatStudio: the campaign's missions, one file of C each. The player
 * writes, F5 checks the code on many inputs, and the panel beside it
 * shows the mission (default), the memory (F7), R-07's explanation
 * (Ctrl+E, and by itself after a pass) or, over everything, the campaign
 * (F6). */

#define SOURCE_MAX 16384
#define STUDIO_WORDS 16 /* the base words, and the mission's function */

typedef enum { VIEW_MISSION, VIEW_MEMORY, VIEW_CAMPAIGN, VIEW_LESSON } View;

typedef struct {
    bool ready;
    int mission;
    int catalog_idx;   /* >= 0 when solving a Catalog CP problem */
    EditorView ed;
    MissionReport report;
    bool has_report;
    bool edited;       /* the text changed since the report */
    bool unsaved;      /* the last attempt to save failed */
    int step;          /* shown by the memory view */
    View view;
    bool focus;        /* the editor takes the whole screen */
    int selected;      /* in the campaign list */
    char status[240];
    bool unchecked;    /* the text changed and was not compiled yet */
    double idle;       /* seconds since the last change */
    VmDiag mistake;    /* what the compiler says about line ed.error */
    bool looked;       /* the compiler has read this file since it was opened */
    bool broken;       /* and found mistake, at the last look */
    VmFacts facts;     /* what the text was made of, then */
    Breaks points;
    int lines[BREAKS_MAX];
    int gained;
    Farm farm;
} Studio;

/* Where the editor goes: beside the panel, or alone on the screen. */
typedef struct {
    int y, w, h;
} EditorBox;

extern Studio studio_state;
extern char studio_source[SOURCE_MAX];
extern Lang studio_lang;
extern KnownWord studio_words[STUDIO_WORDS]; /* the base words and the mission's function */
int studio_set_words(const Mission *m);
const Mission *studio_active_mission(void);
void studio_active_file_name(char *out, size_t size);
const char *studio_starter_for(Lang lang);
bool studio_take_source(void);
bool studio_save_source(bool quiet);
void studio_save_progress(void);
void studio_load_farm(void);
void studio_open(int mission);
void studio_open_problem(int idx);
void studio_switch_mission(int mission);
void studio_open_stage(App *app, int stage);
void studio_next_stage(App *app);
void studio_start_over(void);
void studio_check_source(void);

/* The text now and what is known of it, for R-07. text has to last as long. */
void studio_live(LiveCode *out, char *text, size_t size);
void studio_toggle_point(void);
void studio_jump_point(int from, bool backward);
void studio_go_back(App *app);   /* from a practice mission */
void studio_run_mission(App *app);
EditorBox studio_editor_box(const App *app);

#endif
