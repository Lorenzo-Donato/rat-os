#ifndef RATOS_MACHINE_PARTS_H
#define RATOS_MACHINE_PARTS_H

#include <stdbool.h>
#include <stdint.h>

#include "vm/program.h"
#include "vm/vm.h"

/* What the files of the machine share: values, the steps and the calls. */

/* Where the statement just run sends the program. */
typedef enum { FLOW_NEXT, FLOW_BREAK, FLOW_CONTINUE, FLOW_RETURN, FLOW_GOTO } Flow;

enum { VM_TRACE_TAIL = VM_TRACE_STEPS - VM_TRACE_HEAD, SAMPLE_PERIOD = 16 };

extern int vm_calls[VM_CALL_DEPTH]; /* indices in vm_prog.funcs */
extern int vm_call_depth;
extern int vm_steps;
extern bool vm_in_print, vm_printed_variable;
extern int vm_step_limit;
extern Flow vm_flow;
extern double vm_real_return;
extern int32_t vm_return_value;
extern const Node *vm_host_call; /* the call running a host function */
extern VmSnapshot vm_trace[VM_TRACE_STEPS];
extern int vm_trace_next, vm_trace_skipped;
extern int vm_trace_count;
extern bool vm_trace_truncated;
extern const Node *vm_last_node; /* the step being run */
RATOS_NORETURN void vm_fail_node(const Node *n, const char *fmt, ...);
void vm_warn_overflow(const Node *n);
void vm_take_snapshot(VmSnapshot *snap);
extern VmCoverage *vm_coverage;
extern uint8_t *vm_host_called; /* see vm_record_host */
void vm_tick(const Node *n);
double vm_rounded(double x, VmType type, const Node *n);
bool vm_truth(int idx);
int32_t vm_converted(int idx, VmType type);
struct VarArgs; /* varargs.h */
int32_t vm_call_function(int f, const int32_t *args, const double *reals, const struct VarArgs *more, int result_slot, const Node *from);
int32_t vm_eval_call(const Node *n);
int vm_checked_function(int32_t address, const Node *n); /* stops the program if there is none */
int32_t vm_eval_alloc(const Node *n);
int32_t vm_eval_free(const Node *n);
double vm_change_real(const Node *n);
double vm_eval_real(int idx);
int32_t vm_updated(const Node *n, int32_t old, int32_t value);
int32_t vm_eval(int idx);
void vm_exec(int idx);

/* How many bytes a value of this type takes in memory. */
static inline int vm_size_of(VmType t)
{
    return vm_scalar_bytes(t);
}

/* A value as a place of this type keeps it. */
static inline int32_t vm_fit(VmType t, int32_t value)
{
    if (t == T_SHORT) return (int16_t)(uint16_t)value;
    if (t == T_USHORT) return (uint16_t)value;
    if (t == T_BOOL) return value != 0;
    if (t == T_UCHAR) return (uint8_t)value;
    return t == T_CHAR ? (int8_t)(uint8_t)((uint32_t)value & 0xFFu) : value;
}

static inline int32_t vm_wrap32(int64_t v)
{
    return (int32_t)(uint32_t)(uint64_t)v;
}

#endif
