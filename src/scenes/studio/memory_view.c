#include "core/catalog.h"
#include "scenes/snapshot_view.h"
#include "scenes/studio/views.h"

/* RatStudio's panel around the memory of the last run. */
void memory_view_draw(Grid *g, const PanelData *d)
{
    Style frame = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    SnapshotBox box = {panel_x(g) + 2, STUDIO_Y + 1, studio_panel_w(g) - 4, g->rows - 5 - STUDIO_Y};
    grid_window(g, panel_x(g), STUDIO_Y, studio_panel_w(g), studio_height(g), tr(S_WIN_MEMVIEW), BOX_SINGLE, frame);
    if (d->old_report) {
        grid_print_wrapped(g, box.x, box.y, box.w, 8, tr(S_STUDIO_RUN_AGAIN), style_of(PAL_DIM, PAL_BG, ATTR_NONE));
        return;
    }
    char inputs[240] = "";
    if (d->report != NULL) {
        const Mission *m = d->catalog_idx >= 0 ? &catalog_at(d->catalog_idx)->mission : mission_at(d->mission);
        mission_input_text(m, &d->report->input, inputs, sizeof inputs);
    }
    snapshot_view_draw(g, box, d->report, d->step, inputs);
}
