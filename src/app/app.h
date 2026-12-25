#ifndef RATOS_APP_H
#define RATOS_APP_H

#include <stdbool.h>

#include "core/prefs.h"
#include "core/tutorial.h"
#include "fx/beep.h"
#include "fx/music.h"
#include "term/grid.h"

/* CMake passes the project version; this is only for builds outside CMake. */
#ifndef RATOS_VERSION
#define RATOS_VERSION "0.1.0"
#endif

/* The logical screen: 100 x 30 cells of 8 x 16 pixels = 800 x 480. */
#define SCREEN_COLS 100
#define SCREEN_ROWS 30

typedef enum {
    SCENE_BOOT,
    SCENE_TITLE,
    SCENE_DESK,
    SCENE_STUDIO,
    SCENE_ARENA,
    SCENE_STORY,
    SCENE_GUIDE,
    SCENE_CATALOG,
    SCENE_MEMORIES,
    SCENE_API,
} SceneId;

/* Command-line choices for tests, screenshots and demonstrations. */
typedef struct {
    int grid_cols, grid_rows; /* zero selects automatic layout */
    int frames;              /* stop after this many frames (0 = run until closed) */
    const char *screenshot;  /* save the last frame to this PNG */
    bool soak;               /* render every scripted frame and report timings */
    const char *script;      /* plays the game from this file (app/script.h) */
    const char *record;      /* records frames and sound to this file (app/record.h) */
    const char *data;        /* keep preferences and saves in this folder */
    const char *dump_grid;   /* write the last frame's cells here; the window stays hidden */
    SceneId scene;           /* the first one */
    double boot_time;        /* start the boot sequence at this many seconds */
    bool no_save;            /* do not read or write saved data */
    int arena_workspace;     /* 0-3: the Arena opens on F1..F4 */
    int arena_turns;         /* turns the Arena plays when it opens */
    const char *mission;     /* RatStudio opens this mission, or NULL */
    const char *field;       /* the Arena opens this field */
    int tutorial;            /* start the tutorial at this step; -1 does not */
    const char *title_view;  /* the title opens on "new", "load" or "options" */
    int studio_view;         /* 0 mission, 1 memory, 2 campaign */
    int studio_step;         /* run the mission and show this step; -1 does not run */
} StartOptions;

/* From a practice mission ESC goes back to the activity that sent the
 * player there. */
typedef struct {
    bool on;
    SceneId scene;
    int problem;         /* of the catalog, when it was open in RatStudio; or -1 */
    int mission;         /* the one open before */
} WayBack;

typedef struct {
    Grid grid;
    GridPointer pointer;
    Settings settings;
    Beeper beeper;
    Soundtrack soundtrack;
    double time;         /* seconds since start, advanced once per frame */
    SceneId scene;
    SceneId next_scene;  /* set by a scene to request a switch */
    bool quit;
    Tutorial tutorial;   /* of the open save */
    StartOptions start;
    char notice[200];      /* a short line after a global key, or empty */
    double notice_until;   /* when it goes away */
    char music_toast[96];  /* RAT-FM now-playing toast */
    double music_toast_until;
    WayBack back;
    bool confirm_exit;     /* ESC confirmation dialog active */
    SceneId confirm_target;
    int confirm_sel;       /* 0 = Yes (go back), 1 = No (stay) */
} App;

Settings settings_default(void);

/* Parses command-line flags. Returns false (after printing usage) on a bad flag. */
bool settings_parse_args(int argc, char **argv, Settings *settings, StartOptions *start);

#endif
