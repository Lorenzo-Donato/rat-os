#ifndef RATOS_BOT_H
#define RATOS_BOT_H

#include "arena/run.h"
#include "core/highlight.h"
#include "core/worktree.h"
#include "vm/vm.h"

/* The colony's program: the player's project, built by the RatVM and
 * run once per rat per turn. The program only decides. It reads the
 * state from the start of the turn, filtered by what the colony can see,
 * and records at most one intent per rat; arena_resolve does the rest.
 *
 * The game calls these functions when the project defines them, first
 * the events of the last turn, then on_turn_started. The first action
 * a rat asks for in a turn is the one it gets.
 *   void on_enemy_detected(int x, int y)
 *   void on_resource_depleted(int x, int y)
 *   void on_unit_damaged(int amount)
 *   void on_route_blocked(int dir)
 *   void on_inventory_full(void)
 *   void on_turn_started(void)          required
 *   void on_turn_ended(void)            after the turn; actions are ignored
 *   void on_colony_turn(void)           battles: once per turn, for the
 *                                       whole colony, before its rats
 *   void on_round_started(int event)    battles: when the map changed,
 *                                       before on_colony_turn
 *   void on_rat_lost(int x, int y)      battles: what befell the colony in
 *   void on_work_lost(int kind, int x, int y)  the last turn, told to the
 *   void on_nest_hit(int left)          nest after on_round_started and
 *   void on_hungry(int missing)         before on_colony_turn
 *   void on_enemy_spell(int spell)
 *   void on_item_found(int x, int y, int item)
 *   void on_species(int x, int y, int species)
 *   void on_component(int species, int total)
 *   int on_item(int item, int grade)    battles: what an item is worth to
 *                                       this rat; asked about the one it
 *                                       stands on and the one it wears
 *   void on_craft(int *piece, int n)    battles: the workshop began a
 *                                       piece; sorted, it comes out fine
 *   void on_task(void)                runs: the round's task, before
 *                                       anything else a rat does
 *   void on_spells(void) ...          runs: one for each module the
 *                                       colony took, before on_turn_started
 * In a run, once a rat asked for its action the rest are not called. */

#define BOT_STEP_BUDGET ARENA_STEPS

#define BOT_THRIFTY 350          /* a colony averaging less than this saves charge */
#define BOT_VERY_THRIFTY 200     /* and under this, twice as much */
#define BLACKOUT_SHARE 6         /* in a blackout, one step in this many */

/* What a side may spend now: more on big maps and with a fast clock,
 * less with leaks to pay for. */
int bot_budget(const Arena *a, Side side);

#define BOT_LOG_BYTES 400
#define BOT_MAX_CALLS 8          /* event calls per rat per turn */

typedef enum {
    CB_ENEMY_DETECTED,
    CB_RESOURCE_DEPLETED,
    CB_UNIT_DAMAGED,
    CB_ROUTE_BLOCKED,
    CB_INVENTORY_FULL,
    CB_TURN_STARTED,
    CB_TURN_ENDED,
    CB_COLONY_TURN,
    CB_ROUND_STARTED,
    CB_CRAFT,
    CB_TASK,
    CB_RAT_LOST,
    CB_WORK_LOST,
    CB_NEST_HIT,
    CB_HUNGRY,
    CB_ENEMY_SPELL,
    CB_ITEM,
    CB_ITEM_FOUND,
    CB_TRAP_FOUND,
    CB_SPECIES, CB_COMPONENT,
    CB_MODULES,              /* one for each, in their order */
    CB_COUNT = CB_MODULES + MOD_COUNT - 1
} Callback;

/* One step of a rat's turn: the line about to run, and the variables
 * just before it. */
#define BOT_TRAIL 150

typedef struct {
    int16_t file;            /* see bot_source_at */
    int16_t line;
    char vars[60];           /* "n=7  d=1" */
} BotStep;

/* The last time the program touched a place of memory this turn: what the
 * RatMonitor shows. It never enters the Arena nor the replay hash. */
typedef struct {
    int slot;
    int32_t before, after;
    bool write, valid;
} MemoryAccess;

/* Only attached to the player's program while playing a live turn. */
#define MEMORY_HISTORY 256
typedef struct {
    MemoryAccess access;
    int turn, unit, line;
    bool shared;
    uint64_t revision;
    char path[WT_PATH_BYTES];
} MemoryEvent;

typedef struct {
    MemoryEvent events[MEMORY_HISTORY];
    int turn, next, count;
    bool truncated;
} MemoryHistory;

/* Newest first. The board is common to the colony, personal slots are private. */
const MemoryEvent *bot_access(const MemoryHistory *history, int unit, int offset);

typedef struct {
    int unit_id;
    bool ally;               /* another program than the player's decided */
    bool ran;
    bool failed;
    VmDiag error;
    int steps;
    int calls;               /* callbacks the game called */
    uint32_t heard, missed;  /* one bit for each Callback: called, and not there to be called */
    char called[96];         /* their names, for the diagnostics */
    char output[BOT_LOG_BYTES]; /* what printf wrote */
    Intent intent;
    int acted_in;            /* the file of intent.line: see bot_source_at */
    int ignored;             /* actions after the first */
    int ignored_line;
    VmCoverage lines;        /* the path the program took */
    MemoryAccess personal[2], board[2]; /* last read [0] and last write [1] */
    BotStep trail[BOT_TRAIL]; /* the first steps of the turn, in order */
    int trail_count;
    int leaked;              /* blocks never freed */
    int craft_steps;         /* of on_craft, this turn */
    bool craft_failed;       /* with error */
    char seen[96];           /* "d=2  dist=5": the variables when it asked for the action */
} BotReport;

typedef struct {
    MemoryHistory *history;  /* optional, borrowed for one turn */
    Worktree build;          /* the sources as they were when built */
    int program;             /* RatVM program id, 0 when not built */
    bool ok;
    VmResult result;         /* the build's error and warnings */
    int file_count;          /* files the build used */
    uint64_t revision;       /* of those files; see bot_revision_add */
    unsigned locked;         /* modules whose words do not build: set it before building */
    const ArenaLog *earlier; /* with an ally, the turn when the colony was the other's to run; or NULL */
    uint32_t coached;        /* what a rival's project was made for: see run_rival.c */
    bool has[CB_COUNT];
    VmFunction funcs[VM_MAX_FUNCS]; /* for the profile */
    int func_count;
    Intent last[ARENA_MAX_UNITS]; /* what each rat asked last turn */
    int ordered_in;          /* the file of this turn's ColonyOrder.line; -1: it gave no order */
} BotProgram;

void bot_init(BotProgram *p);
void bot_free(BotProgram *p);

/* Builds every .c and .h outside tests/. Returns p->ok. */
bool bot_build(BotProgram *p, const Worktree *wt);

/* What a build is made of, in one number: start from 0 and add every
 * source file in the project's order. The same number means the same
 * program; a file added, removed, renamed or changed gives another. */
bool bot_is_source(const char *path);
uint64_t bot_revision_add(uint64_t revision, const char *path, const char *text);

/* Decides a colony's intents and orders for the next turn. last is what
 * the previous turn reported, for the events. Other sides are left alone.
 * reports is indexed like a->units, with what the colony as a whole did
 * in mind.
 *
 * Two programs can run one colony: pilot 0 or 1 plans only its own rats,
 * and on_colony_turn every other turn. EVERY_PILOT plans them all. */
#define EVERY_PILOT (-1)
void bot_plan(BotProgram *p, Arena *a, Side side, int pilot, const ArenaLog *last, TurnInput *in,
              BotReport reports[ARENA_MAX_UNITS], BotReport *mind);

/* The text of a file as it was built, and its index in the coverage of
 * the reports; NULL if the build does not have it. */
const char *bot_source(const BotProgram *p, const char *path, int *index);

/* The other way round: the text of the source file at an index, and its
 * path; NULL if there is none. */
const char *bot_source_at(const BotProgram *p, int index, const char **path);

/* The function a line belongs to; "" if none does. */
const char *bot_function_at(const BotProgram *p, int file, int line);

/* A line of a file, from 1, without its indentation. */
void bot_line_at(const BotProgram *p, int file, int line, char *out, size_t size);

/* "lib.c:101", where the action of a report was asked for. */
void bot_acted_at(const BotProgram *p, const BotReport *r, char *out, size_t size);

/* Marks the order of a side whose programs thought with few steps. */
void bot_note_thrift(const Arena *a, Side side, const BotReport reports[ARENA_MAX_UNITS], const BotReport *mind, TurnInput *in);

/* Calls on_turn_ended for every rat of the pilot still standing. */
void bot_turn_ended(BotProgram *p, Arena *a, Side side, int pilot, BotReport reports[ARENA_MAX_UNITS]);

/* Adds an EV_SCRIPT_ERROR for every rat whose program failed. */
void bot_report_errors(const Arena *a, const BotReport reports[ARENA_MAX_UNITS], ArenaLog *log);

/* One whole turn: the program decides, the bugs decide, the rules
 * resolve, errors join the log, on_turn_ended runs. log holds the last
 * turn's events on entry (for the callbacks) and this turn's on return. */
void bot_play_turn(BotProgram *p, Arena *a, ArenaLog *log, BotReport reports[ARENA_MAX_UNITS]);

/* The names the editor highlights and suggests: the API, with how each
 * function is called, the constants and the callbacks. */
const KnownWord *bot_words(int *count);
const char *bot_word_name(int i); /* every name the game offers, in order; NULL past the last */
bool bot_words_complete(void);  /* for the tests */
const char *bot_callback_name(Callback cb);
static inline Callback bot_module_callback(Module m) { return (Callback)(CB_MODULES + (int)m - 1); }

/* The modules a side of a run still does not have, as MODULE_BITs. */
unsigned bot_locks(const Arena *a, Side side);

/* A region of memory the monitor watches: positions of one rat's memory
 * or of the shared board. */
typedef struct {
    bool shared;
    int from, to;
} BotWatch;

#define BOT_WATCH_MAX 4

/* What the player's program watches from now on: reset clears the regions
 * and the last hit, add extends the list (up to BOT_WATCH_MAX), and hit
 * tells the first watched region touched, with the rat that did it (-1
 * for the colony as a whole). */
void bot_watch_reset(void);
void bot_watch_add(bool shared, int from, int to);
bool bot_watch_hit(bool *shared, int *slot, int *unit);

#endif
