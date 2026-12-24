/* The kernel command: how the player's RatKernel stands and, when its
 * first parts are ready, the folder with it and how to start it. */
#include <stdio.h>

#include "raylib.h"

#include "core/mission.h"
#include "kernel/build.h"
#include "scenes/terminal_parts.h"

/* Of the parts never written, only the first: it is the next step. */
static void print_parts(const KernelBuild *b)
{
    static const StrId ids[] = {
        [KERNEL_PART_EMPTY] = S_KN_EMPTY, [KERNEL_PART_FAILS] = S_KN_FAILS, [KERNEL_PART_READY] = S_KN_READY,
    };
    static const PaletteIndex colors[] = {
        [KERNEL_PART_EMPTY] = PAL_DIM, [KERNEL_PART_FAILS] = PAL_FAULT, [KERNEL_PART_READY] = PAL_SIGNAL,
    };
    bool empty = false;
    for (int i = 0; i < KERNEL_PARTS; i++) {
        if (b->parts[i] == KERNEL_PART_EMPTY && empty) {
            continue;
        }
        empty = empty || b->parts[i] == KERNEL_PART_EMPTY;
        char name[KERNEL_NAME_BYTES];
        char line[200];
        kernel_part_file(i, name, sizeof name);
        snprintf(line, sizeof line, tr(ids[b->parts[i]]), name, mission_at(kernel_part_mission(i))->title[i18n_lang()]);
        terminal_print(line, colors[b->parts[i]]);
    }
}

static void print_written(const KernelBuild *b)
{
    char line[1000];
    terminal_print(tr(S_KN_WRITTEN), PAL_SIGNAL);
    terminal_print(b->folder, PAL_AMBER);
    if (b->missing > 0) {
        snprintf(line, sizeof line, tr(S_KN_MISSING), b->missing);
        terminal_print(line, PAL_PHOSPHOR);
    }
    if (b->kept > 0) {
        snprintf(line, sizeof line, tr(S_KN_KEPT), b->kept_name, b->kept);
        terminal_print(line, PAL_PHOSPHOR);
    }
    terminal_print(tr(S_KN_HOW), PAL_PHOSPHOR);
#ifdef _WIN32
    snprintf(line, sizeof line, "powershell -ExecutionPolicy Bypass -File \"%s/build.ps1\"", b->folder);
#else
    snprintf(line, sizeof line, "sh \"%s/build.sh\"", b->folder);
#endif
    terminal_print(line, PAL_AMBER);
    SetClipboardText(line);
    snprintf(line, sizeof line, tr(S_KN_COPIED), i18n_lang() == LANG_PT ? "LEIAME.md" : "README.md");
    terminal_print(line, PAL_PHOSPHOR);
}

void terminal_kernel(App *app)
{
    static KernelBuild b; /* large */
    char line[1000];
    (void)app;
    kernel_build(i18n_lang(), &b);
    if (b.state == KERNEL_NO_SAVE) {
        terminal_print(tr(S_KN_NO_SAVE), PAL_AMBER);
        return;
    }
    terminal_print(tr(S_KN_TITLE), PAL_SIGNAL);
    print_parts(&b);
    switch (b.state) {
    case KERNEL_CLASH: {
        char where[VM_MSG_BYTES + 96];
        vm_format_diag(&b.diag, "kernel.c", where, sizeof where);
        snprintf(line, sizeof line, tr(S_KN_CLASH), where);
        terminal_print(line, PAL_FAULT);
        break;
    }
    case KERNEL_NOT_WRITTEN:
        snprintf(line, sizeof line, tr(S_KN_DISK), b.folder);
        terminal_print(line, PAL_FAULT);
        break;
    case KERNEL_WRITTEN:
        print_written(&b);
        break;
    default:
        terminal_print(tr(S_KN_OPEN), PAL_AMBER);
        break;
    }
}
