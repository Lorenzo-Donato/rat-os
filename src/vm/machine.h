#ifndef RATOS_VM_MACHINE_H
#define RATOS_VM_MACHINE_H

#include "vm/program.h"

/* Internal to the RatVM: runs the functions of vm_prog. */
void vm_machine_reset(int step_limit);
void vm_machine_run(int func, const int32_t *args, int argc);

/* Copies what the run left behind: output, steps, trace, result. */
void vm_machine_report(VmResult *out, bool ok);

#endif
