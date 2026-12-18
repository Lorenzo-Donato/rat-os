#include "vm/source.h"

#include <stdio.h>
#include <string.h>

#include "vm/messages.h"

VmSource vm_sources[2];

int vm_find_file(const char *name)
{
    for (int i = 0; i < vm_src.count; i++) {
        if (strcmp(vm_src.names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

RATOS_NORETURN void vm_vfail_in(int file, int line, int col, const char *fmt, va_list ap)
{
    vsnprintf(vm_src.diag.msg, sizeof vm_src.diag.msg, vm_text(fmt), ap);
    snprintf(vm_src.diag.file, sizeof vm_src.diag.file, "%s",
             file >= 0 && file < vm_src.count ? vm_src.names[file] : "");
    vm_src.diag.kind = vm_src.phase;
    vm_src.diag.line = line;
    vm_src.diag.col = col;
    longjmp(vm_src.escape, 1);
}

RATOS_NORETURN void vm_fail_in(int file, int line, int col, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vm_vfail_in(file, line, col, fmt, ap);
}
