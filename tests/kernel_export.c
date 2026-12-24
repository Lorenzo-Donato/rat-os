/* Writes a finished RatKernel as the game would, for tests/kernel_boot.py
 * to compile and start in QEMU. usage: kernel_export FOLDER pt|en */
#include <stdio.h>
#include <string.h>

#include "kernel/build.h"
#include "kernel_parts.h"

int main(int argc, char **argv)
{
    static const char *const sources[KERNEL_PARTS] = {CELL_ANSWER, WRITE_ANSWER, NUMBER_ANSWER};
    static KernelBuild build; /* large */
    if (argc != 3) {
        fprintf(stderr, "usage: kernel_export FOLDER pt|en\n");
        return 2;
    }
    for (int i = 0; i < KERNEL_PARTS; i++) {
        if (kernel_part_state(i, sources[i]) != KERNEL_PART_READY) {
            return 1;
        }
    }
    kernel_write(argv[1], sources, strcmp(argv[2], "en") == 0 ? LANG_EN : LANG_PT, &build);
    return build.state == KERNEL_WRITTEN && build.kept == 0 ? 0 : 1;
}
