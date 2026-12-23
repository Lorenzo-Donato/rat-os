#ifndef RATOS_STUDIO_VIEWS_H
#define RATOS_STUDIO_VIEWS_H

#include "core/brain.h"
#include "core/farm.h"
#include "core/mission.h"
#include "term/grid.h"
#include "term/split.h"

/* What RatStudio draws around the editor. Each view gets only what it
 * shows and keeps no state. */

enum { STUDIO_Y = 2, PANEL_W_DEFAULT = 40 };

/* Dynamic right-panel width (resizable by dragging the window border). */
SplitRow studio_columns(const Grid *g);
int studio_panel_w(const Grid *g);

static inline int panel_x(const Grid *g) { return g->cols - studio_panel_w(g); }
static inline int studio_height(const Grid *g) { return g->rows - STUDIO_Y - 3; }

typedef struct {
    int mission;
    int catalog_idx;              /* >= 0 when solving a Catalog CP problem */
    const MissionReport *report;  /* NULL before the first run */
    int step;
    const Brain *brain;
    const Farm *farm;
    bool old_report;              /* the text changed since that run */
    bool touring;                 /* R-07 leads: nothing about the next stage */
} PanelData;

/* The mission, the feedback, the warnings and the output. */
void panel_draw(Grid *g, const PanelData *d);

/* The idea, the mistake or the solution, explained (Ctrl+E). */
void lesson_view_draw(Grid *g, const PanelData *d);

/* Steps the memory view can show: the trace and the end of the run. */
int memory_steps(const MissionReport *report);
const VmSnapshot *memory_snapshot(const MissionReport *report, int step);
void memory_line(const MissionReport *report, int step, char *out, size_t size);

/* Memory vision: the stack, the heap and where each pointer leads. */
void memory_view_draw(Grid *g, const PanelData *d);

/* The trail and what RatBrain thinks. selected and open are stages. */
void campaign_view_draw(Grid *g, const Brain *brain, int selected, int open);

StrId concept_name(Concept c);

#endif
