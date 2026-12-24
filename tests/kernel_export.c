/* Writes a finished RatKernel as the game would, for tests/kernel_boot.py
 * to compile and start in QEMU. With a number, only that many parts are ready.
 * usage: kernel_export FOLDER pt|en [PARTS] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kernel/build.h"
#include "kernel_parts.h"

int main(int argc, char **argv)
{
    static const char *sources[KERNEL_PARTS] = KERNEL_ANSWERS;
    static KernelBuild build; /* large */
    if (argc != 3 && argc != 4) {
        fprintf(stderr, "usage: kernel_export FOLDER pt|en [PARTS]\n");
        return 2;
    }
    for (int i = 0; i < KERNEL_PARTS; i++) {
        if (argc == 4 && i >= atoi(argv[3])) {
            sources[i] = NULL;
            continue;
        }
        if (kernel_part_state(i, sources[i]) != KERNEL_PART_READY) {
            return 1;
        }
    }
    kernel_write(argv[1], sources, strcmp(argv[2], "en") == 0 ? LANG_EN : LANG_PT, &build);
    return build.state == KERNEL_WRITTEN && build.kept == 0 ? 0 : 1;
}
