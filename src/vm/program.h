#ifndef RATOS_VM_PROGRAM_H
#define RATOS_VM_PROGRAM_H

#include "vm/source.h"

/* Internal to the RatVM: the compiled program, the only thing the parser
 * hands to the machine. Fixed arrays: a program can be refused for being
 * too big, but it never takes memory from the game. */

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_NE, OP_AND, OP_OR,
} BinOp;

typedef enum {
    N_NUM, N_VAR, N_BIN, N_NEG, N_NOT, N_CALL,
    S_DECL, S_ASSIGN, S_PRINTF, S_IF, S_WHILE, S_FOR, S_BLOCK, S_RETURN, S_CALL,
} NodeKind;

typedef struct {
    NodeKind kind;
    int file;
    int line;
    int col;
    int op;             /* N_BIN; N_CALL: 1 for a host function */
    int32_t value;      /* N_NUM; N_CALL: function index */
    int slot;           /* N_VAR, S_DECL, S_ASSIGN */
    int a, b, c, d;     /* children; -1 when absent */
    int next;           /* next statement, or next argument; -1 at the end */
    int argc;           /* S_PRINTF, N_CALL: number of arguments */
    char fmt[256];      /* S_PRINTF: format string */
    char name[VM_NAME_BYTES]; /* S_DECL: variable name */
} Node;

typedef struct {
    char name[VM_NAME_BYTES];
    bool returns_void;
    int param_count;
    char params[VM_MAX_PARAMS][VM_NAME_BYTES];
    int body;          /* block node, or -1 while only declared */
    int slot_count;
    int file, line, col;          /* where it was defined (or declared) */
    bool used;
    int use_file, use_line, use_col; /* first call, for "undefined reference" */
} FuncEntry;

typedef struct {
    Node nodes[VM_MAX_NODES];
    int node_count;
    FuncEntry funcs[VM_MAX_FUNCS];
    int func_count;
    const VmHost *host;
    VmDiag warnings[VM_MAX_WARNINGS]; /* never stop the program */
    int warning_count;
} VmProgram;

extern VmProgram vm_prog;

int vm_lookup_func(const char *name); /* index or -1 */
void vm_copy_name(char *dst, const char *src);

#endif
