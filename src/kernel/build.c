#include "kernel/build.h"

#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/mission.h"
#include "core/saves.h"
#include "kernel/stamps.h"

static bool same_text(const char *path, const char *text)
{
    static char there[KERNEL_FILE_BYTES + KERNEL_SOURCE_BYTES];
    return file_read(path, there, sizeof there) && strcmp(there, text) == 0;
}

/* The file is as the game left it, maybe in an older version. */
static bool untouched(const Stamps *stamps, const char *name, const char *path)
{
    static char there[KERNEL_FILE_BYTES + KERNEL_SOURCE_BYTES];
    return file_read(path, there, sizeof there) && stamps_fit(stamps, name, there);
}

static bool write_parts(const char *folder, const char *const sources[KERNEL_PARTS])
{
    for (int i = 0; i < KERNEL_PARTS; i++) {
        char name[KERNEL_NAME_BYTES];
        char path[800];
        if (sources[i] == NULL) {
            continue;
        }
        kernel_part_file(i, name, sizeof name);
        snprintf(path, sizeof path, "%s/%s", folder, name);
        if (!same_text(path, sources[i]) && !file_write(path, sources[i])) {
            return false;
        }
    }
    return true;
}

/* The set the linker will see: a new source replaces its part, and a part
 * without one keeps the last approved file already in the folder. */
static void effective_parts(const char *folder, const char *const sources[KERNEL_PARTS],
                            const char *effective[KERNEL_PARTS])
{
    static char kept[KERNEL_PARTS][KERNEL_SOURCE_BYTES];
    for (int i = 0; i < KERNEL_PARTS; i++) {
        char name[KERNEL_NAME_BYTES];
        char path[800];
        effective[i] = sources[i];
        if (sources[i] != NULL) {
            continue;
        }
        kernel_part_file(i, name, sizeof name);
        snprintf(path, sizeof path, "%s/%s", folder, name);
        if (file_read(path, kept[i], sizeof kept[i])) {
            effective[i] = kept[i];
        }
    }
}

static bool write_ready_files(const char *folder, Lang lang, KernelBuild *out)
{
    static char text[KERNEL_FILE_BYTES];
    static Stamps stamps;
    stamps_load(&stamps, folder);
    for (int i = 0; i < kernel_embedded_count; i++) {
        char name[KERNEL_NAME_BYTES];
        char path[800];
        if (!kernel_file(i, lang, name, sizeof name, text, sizeof text)) {
            continue;
        }
        snprintf(path, sizeof path, "%s/%s", folder, name);
        if (!same_text(path, text)) {
            if (file_exists(path) && !untouched(&stamps, name, path)) {
                if (out->kept++ == 0) {
                    snprintf(out->kept_name, sizeof out->kept_name, "%s", name);
                }
                continue;
            }
            if (!file_write(path, text)) {
                return false;
            }
        }
        stamps_put(&stamps, name, text);
    }
    return stamps_save(&stamps, folder);
}

void kernel_write(const char *folder, const char *const sources[KERNEL_PARTS], Lang lang, KernelBuild *out)
{
    const char *effective[KERNEL_PARTS];
    out->kept = 0;
    out->kept_name[0] = 0;
    snprintf(out->folder, sizeof out->folder, "%s", folder);
    effective_parts(folder, sources, effective);
    if (!kernel_parts_link(effective, &out->diag)) {
        out->state = KERNEL_CLASH;
        return;
    }
    bool ok = file_make_dir(folder) && write_parts(folder, sources) && write_ready_files(folder, lang, out);
    out->state = ok ? KERNEL_WRITTEN : KERNEL_NOT_WRITTEN;
}

void kernel_build(Lang lang, KernelBuild *out)
{
    static char texts[KERNEL_PARTS][KERNEL_SOURCE_BYTES];
    const char *sources[KERNEL_PARTS];
    char folder[sizeof out->folder];
    memset(out, 0, sizeof *out);
    if (!saves_kernel_path(folder, sizeof folder)) {
        out->state = KERNEL_NO_SAVE;
        return;
    }
    bool starts = true;
    for (int i = 0; i < KERNEL_PARTS; i++) {
        char name[64];
        char path[700];
        mission_file_name(kernel_part_mission(i), name, sizeof name);
        bool found = save_file_path(name, path, sizeof path) && file_read_or_backup(path, texts[i], sizeof texts[i]);
        sources[i] = found ? texts[i] : NULL;
        out->parts[i] = kernel_part_state(i, sources[i]);
        if (out->parts[i] != KERNEL_PART_READY) {
            sources[i] = NULL;
            out->missing++;
            starts = starts && i >= KERNEL_FIRST_PARTS;
        }
    }
    if (!starts) {
        out->state = KERNEL_PARTS_OPEN;
    } else {
        kernel_write(folder, sources, lang, out);
    }
}
