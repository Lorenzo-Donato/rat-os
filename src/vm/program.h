#ifndef RATOS_VM_PROGRAM_H
#define RATOS_VM_PROGRAM_H

#include "vm/source.h"

/* Internal to the RatVM: the compiled program, the only thing the parser
 * hands to the machine. Fixed arrays: a program can be refused for being
 * too big, but it never takes memory from the game. */

typedef enum { T_VOID, T_INT, T_INT_PTR, T_INT_PTR2, T_VOID_PTR } VmType;

static inline bool vm_is_pointer(VmType t)
{
    return t == T_INT_PTR || t == T_INT_PTR2 || t == T_VOID_PTR;
}

typedef enum {
    OP_NONE,
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_NE, OP_AND, OP_OR,
} BinOp;

typedef enum {
    N_NUM,      /* value */
    N_VAR,      /* the value in slot */
    N_ADDR,     /* the address of slot */
    N_LOAD,     /* the value at address a */
    N_OFFSET,   /* pointer a moved by b elements; op OP_ADD or OP_SUB */
    N_DISTANCE, /* elements between pointers a and b */
    N_BIN, N_NEG, N_NOT,
    N_COND,     /* a ? b : c */
    N_SET,      /* slot op= a, as a value; the old one when value is 1 (x++) */
    N_PUT,      /* *a op= b, the same way */
    N_CALL,     /* value: function index; b: arguments */
    N_HOST,     /* value: host function index; b: arguments */
    N_ALLOC,    /* a: count, b: size or -1; calloc when op is 1 */
    N_FREE,     /* a: address */
    S_DECL,     /* slot, cells, name; a: initializer; b: array initializer; d: next declarator */
    S_ASSIGN,   /* slot op= a */
    S_STORE,    /* *a op= b */
    S_PRINTF, S_IF, S_WHILE, S_FOR, S_BLOCK, S_RETURN, S_CALL,
    S_DO,       /* body b, then condition a */
    S_BREAK, S_CONTINUE,
} NodeKind;

typedef struct {
    NodeKind kind;
    VmType type;        /* of the value; S_DECL: of one element */
    int file;
    int line;
    int col;
    BinOp op;
    int32_t value;
    int slot;
    int cells;
    bool array;         /* S_DECL */
    bool listed;        /* S_DECL: has a {...} initializer; N_SET, N_PUT: in parentheses */
    int a, b, c, d;     /* children; -1 when absent */
    int next;           /* next statement, or next argument; -1 at the end */
    int argc;           /* S_PRINTF, N_CALL, N_HOST: number of arguments */
    char fmt[256];      /* S_PRINTF: format string */
    char name[VM_NAME_BYTES]; /* S_DECL: variable name */
} Node;

typedef struct {
    char name[VM_NAME_BYTES];
    VmType type;
} Param;

typedef struct {
    char name[VM_NAME_BYTES];
    VmType returns;
    int param_count;
    Param params[VM_MAX_PARAMS];  /* parameter i lives in slot i * 2 */
    int body;          /* block node, or -1 while only declared */
    int cells;         /* of its frame */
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
