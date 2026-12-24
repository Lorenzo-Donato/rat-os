#ifndef RATOS_DIAGRAM_H
#define RATOS_DIAGRAM_H

#include <stdbool.h>

#include "core/i18n.h"
#include "term/grid.h"

/* Rat Whiteboard Diagram Engine ("Lousa dos Ratinhos"):
 * Headless, Grid-based procedural drawing engine where R-07 and helper rats
 * illustrate C memory, primitive types, arrays, 2D matrices, pointers, heap
 * allocation, BFS wavefronts, RatVM-vs-GCC honesty, and engineering trade-offs
 * across animated step-by-step frames. */

typedef enum {
    DIAG_NONE = -1,
    DIAG_TYPES = 0,       /* Primitive types, byte widths, int vs double division */
    DIAG_ARRAYS,          /* 1D contiguous arrays, 0-based indices, bounds wall */
    DIAG_MATRIX,          /* 2D matrices m[y][x], row-major y*W+x, 4-way neighbors */
    DIAG_POINTERS,        /* Addresses (&x), pointer arrows (*p), in-place mutation */
    DIAG_MEMORY_MAP,      /* Stack (0x1000), Globals (0x6000), Heap (0x8000), Text */
    DIAG_DYNAMIC,         /* malloc (?) vs calloc (0) vs free & leak radar */
    DIAG_BFS,             /* Grid BFS wavefront ripples + FIFO queue + visited */
    DIAG_RATVM_VS_GCC,    /* Honest comparison: RatVM subset vs native GCC/Clang */
    DIAG_TRADEOFFS,       /* Clarity vs Steps vs Memory & multiple valid paths */
    DIAG_FUNCTIONS,       /* Who calls main, what return gives back, static */
    DIAG_PATTERNS,        /* A drawing as a table: line, spaces, stars */
    DIAG_THREADS,         /* create, join, a lost sum and the mutex */
    DIAG_BITS,            /* What a place is worth, the four gestures, a field */
    DIAG_CALLBACKS,       /* A pointer to a function, a table of them, trades */
    DIAG_DATA,            /* AoS and SoA, and systems over columns */
    DIAG_PASSING,         /* A copy of the value, of the address, and int ** */
    DIAG_TEXTS,           /* Where a text ends, char * inside it, char ** */
    DIAG_COUNT,
} DiagramId;

/* Metadata for each diagram. */
int diagram_frame_count(DiagramId id);
const char *diagram_title(DiagramId id, Lang lang);
const char *diagram_caption(DiagramId id, int frame, Lang lang);

/* Maps a RatStudio mission id (e.g. "tipos", "grade", "labirinto") to its
 * illustrated diagram, or DIAG_NONE when no diagram applies. */
DiagramId diagram_for_mission(const char *mission_id);

/* Full interactive whiteboard canvas (used in R-07's Academy; needs >= 64x10). */
void diagram_draw_full(Grid *g, int x, int y, int w, int h,
                       DiagramId id, int frame, Lang lang);

/* Compact whiteboard canvas (used in RatStudio's Ctrl+E panel; fits 36x8). */
void diagram_draw_compact(Grid *g, int x, int y, int w, int h,
                          DiagramId id, int frame, Lang lang);

#endif
