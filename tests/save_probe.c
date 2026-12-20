/* Each call runs in a separate process. Only this binary has fault hooks. */
#include "core/files.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *fault;

bool io_fault(const char *step)
{
    if (!strcmp(fault, "partial") && !strcmp(step, "short")) return true;
    if (strcmp(step, fault) != 0) return false;
    if (!strcmp(step, "partial") || !strcmp(step, "written") ||
        !strcmp(step, "rotated") || !strcmp(step, "published")) _Exit(77);
    errno = ENOSPC;
    return true;
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    fault = argv[1];
    if (!strcmp(fault, "read")) {
        char text[256];
        if (!file_read_record(argv[2], text, sizeof text)) return 1;
        fputs(text, stdout);
        return 0;
    }
    return file_write_record("save.ini", argv[2]) ? 0 : 1;
}
