#include "kernel/parts.h"

#include <stdio.h>
#include <string.h>

#include "core/mission.h"
#include "kernel/files.h"

static const char *const missions[KERNEL_PARTS] = {"celula", "escreve", "numero", "rola", "panico"};

int kernel_part_mission(int part)
{
    return mission_find(missions[part]);
}

void kernel_part_file(int part, char *out, size_t size)
{
    snprintf(out, size, "%s.c", missions[part]);
}

KernelPartState kernel_part_state(int part, const char *source)
{
    static MissionReport rep; /* large */
    if (source == NULL) {
        return KERNEL_PART_EMPTY;
    }
    mission_check(mission_at(kernel_part_mission(part)), source, &rep);
    return rep.status == MISSION_PASSED ? KERNEL_PART_READY : KERNEL_PART_FAILS;
}

/* The text of video.h, the header the parts share with the kernel. */
static bool find_header(char *text, size_t size)
{
    char name[KERNEL_NAME_BYTES];
    for (int i = 0; i < kernel_embedded_count; i++) {
        if (kernel_file(i, LANG_EN, name, sizeof name, text, size) && strcmp(name, "video.h") == 0) {
            return true;
        }
    }
    return false;
}

bool kernel_parts_link(const char *const sources[KERNEL_PARTS], VmDiag *diag)
{
    static VmResult result; /* large */
    static char header[KERNEL_FILE_BYTES];
    static const VmHost host = {NULL, 0, NULL, 0, NULL, 0};
    char names[KERNEL_PARTS][KERNEL_NAME_BYTES];
    VmFile files[KERNEL_PARTS + 2];
    int count = 0;
    memset(diag, 0, sizeof *diag);
    if (!find_header(header, sizeof header)) {
        return false;
    }
    for (int i = 0; i < KERNEL_PARTS; i++) {
        kernel_part_file(i, names[i], sizeof names[i]);
        files[count++] = (VmFile){names[i], sources[i]};
    }
    files[count++] = (VmFile){"video.h", header};
    files[count++] = (VmFile){"kernel.c", "int main(void) { return 0; }\n"};
    if (vm_compile(files, count, &host, &result) != 0) {
        return true;
    }
    *diag = result.diag;
    return false;
}
