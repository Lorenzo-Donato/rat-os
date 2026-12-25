#ifndef RATOS_MEMORIES_STATE_H
#define RATOS_MEMORIES_STATE_H

#include <stdbool.h>

#include "app/app.h"
#include "core/i18n.h"
#include "guide/ladder.h"
#include "guide/live_code.h"
#include "memories/judge.h"
#include "memories/ledger.h"
#include "memories/native.h"
#include "memories/memories.h"
#include "memories/progress.h"
#include "memories/sandbox.h"
#include "scenes/editor_view.h"

/* What the files of the Rat Memories scene share. The scene has four
 * places: the archive (the list of exercises), an exercise, the Memory
 * Sandbox and the native laboratory. In all of them F1-F4 are its own, as in the Arena. */

typedef enum { PLACE_ARCHIVE, PLACE_EXERCISE, PLACE_LAB, PLACE_NATIVE } MemoryPlace;
typedef enum { TAB_THEORY, TAB_EDITOR, TAB_MEMORY, TAB_DEBUG } MemoryTab;

#define MEMORIES_SOURCE_MAX 16384
#define MEMORIES_GUESS_BYTES 64

typedef struct {
    bool ready;
    MemoryPlace place;
    Lang lang;              /* of the starting text shown */
    char status[300];

    /* the archive: exercises, and the sandbox and the laboratory after them */
    int selected;
    bool theory_open;
    int theory_scroll;

    /* the exercise */
    int exercise;
    MemoryTab tab;
    bool focus;             /* the editor takes the whole screen */
    EditorView ed;
    bool unchecked;         /* changed and not compiled yet */
    bool unsaved;           /* the last attempt to save failed */
    double idle;            /* seconds since the last change */
    VmDiag mistake;         /* what the compiler says about line ed.error */
    bool looked, broken;    /* the compiler has read it, and found mistake */
    VmFacts facts;          /* what the text was made of, at the last look */
    MissionReport report;
    bool has_report;
    bool edited;            /* the text changed since the report */
    MemoryVerdict verdict;
    HeapEvent events[LEDGER_MAX];
    int event_count;
    int step;
    HintLevel hint;
    int mission_scroll;
    char guess[MEMORIES_GUESS_BYTES];
    char answered[MEMORIES_GUESS_BYTES]; /* the guess the report is about */

    /* the sandbox */
    Sandbox lab;
    int lab_block;          /* the one the player points at */

    /* the native laboratory */
    NativeLab native;
    int native_load;        /* the one the player points at */
} MemoriesView;

extern MemoriesView memories_view;

Style memories_ink(PaletteIndex color);
void memories_say(const char *fmt, ...);
StrId memories_mode_name(MemoryMode mode);
StrId memories_mode_how(MemoryMode mode);

/* --- work.c: an exercise from its opening to its end --- */
const MemoryExercise *memories_open_one(void);
void memories_open(int exercise);
bool memories_keep_source(bool quiet);   /* false if it could not be saved */
bool memories_leave_exercise(int going); /* false once, if the text would be lost; going names the exit */
void memories_check_source(void);        /* saves it and marks a mistake */
void memories_live(LiveCode *out, char *text, size_t size); /* the text now, for R-07 */
void memories_start_over(void);
void memories_swap_language(void);
void memories_run(App *app);
void memories_go_to_step(App *app, int step);
int memories_last_step(void);
bool memories_may_look(void);            /* the memory gives nothing away */

/* --- places --- */
void archive_input(App *app);
void archive_draw(Grid *g);
void exercise_input(App *app, double dt);
void exercise_draw(Grid *g);
void lab_enter(void);
void lab_input(App *app);
void lab_draw(Grid *g);
void native_enter(void);
void native_input(App *app);
void native_watch(App *app);             /* once a frame, wherever the player is */
void native_draw(Grid *g);

/* --- inspector.c: the panels beside the code --- */
void inspector_draw_heap(Grid *g, int x, int y, int w, int h);
void inspector_draw_memory(Grid *g, int x, int y, int w, int h);
void inspector_draw_debug(Grid *g, int x, int y, int w, int h);

/* --- pages.c: what is read, in the handbook's markup --- */
const char *memories_mission_page(void);
const char *memories_theory_page(int exercise);

/* The page of a chapter, and the bars every place has. */
void memories_draw_bars(Grid *g, int chapter, StrId help);

#endif
