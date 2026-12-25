#include "progress/progress.h"

#include <string.h>

#include "core/saves.h"

static Brain brain;
static bool loaded;

Brain *progress(void)
{
    char path[SAVE_PATH_BYTES];
    if (!loaded) {
        memset(&brain, 0, sizeof brain);
        loaded = true;
        int source = 0;
        if (save_file_path("campanha.dat", path, sizeof path) && brain_load_from(path, &brain, &source) && source > 0) {
            saves_note_recovery();
        }
    }
    return &brain;
}

void progress_save(void)
{
    char path[SAVE_PATH_BYTES];
    if (loaded && save_file_path("campanha.dat", path, sizeof path)) {
        brain_save(path, &brain);
    }
}

void progress_forget(void)
{
    loaded = false;
}
