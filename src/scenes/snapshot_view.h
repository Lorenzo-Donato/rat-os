#ifndef RATOS_SNAPSHOT_VIEW_H
#define RATOS_SNAPSHOT_VIEW_H

#include "core/mission.h"
#include "term/grid.h"

/* Memory vision, for any screen that runs a mission: the stack, the heap
 * and where each pointer leads, at one step of the run. */

/* Steps there are to show: the trace and the end of the run. */
int memory_steps(const MissionReport *report);
const VmSnapshot *memory_snapshot(const MissionReport *report, int step);
void memory_line(const MissionReport *report, int step, char *out, size_t size);

/* Where to draw, without a frame. */
typedef struct {
    int x, y, w, h;
} SnapshotBox;

/* inputs: what the run read, or "". */
void snapshot_view_draw(Grid *g, SnapshotBox box, const MissionReport *report, int step, const char *inputs);

#endif
