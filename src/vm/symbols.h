#ifndef RATOS_VM_SYMBOLS_H
#define RATOS_VM_SYMBOLS_H

#include "vm/lexer.h"
#include "vm/program.h"
#include "vm/types.h"

/* Internal to the parser: the names in scope, token questions, and the
 * nodes being built. */

typedef struct {
    char name[VM_NAME_BYTES];
    VmType type;     /* of one element */
    int length;      /* elements of an array, 0 for a single variable */
    int row;         /* elements of each row of a matrix */
    int32_t address; /* of a global or static one; 0: it lives in slot */
    int callback;    /* 1 + signature function index, 0 for ordinary objects */
    int global;      /* index in vm_prog.globals, with an address */
    bool constant;   /* const: only its initializer gives it a value */
    int depth;
    int slot;
    int line;
    int col;
    bool read;       /* used in an expression */
    bool assigned;   /* has a value, from its initializer or an assignment */
} VarEntry;

/* --- the translation unit and the function being parsed --- */
void sym_unit_begin(int file);
void sym_function_begin(int func);
void sym_function_end(void);
int sym_function(void);               /* index in vm_prog.funcs */
int sym_function_cells(void);         /* cells its variables take */
void sym_set_visible(int func);       /* declared in this unit */

/* --- variables --- */
void sym_scope_enter(void);
void sym_scope_exit(void);            /* warns about variables never read */
VarEntry *sym_var(const char *name);  /* NULL if not in scope */
VarEntry *sym_declare(const char *name, VmType type, int length, int row, int line, int col);
VarEntry *sym_declare_static(int global, int line, int col); /* names one of vm_prog.globals here */
int sym_reserve_bytes(int bytes, int line, int col);           /* anonymous room in the frame */
int sym_unit(void);                   /* the file being compiled */
bool sym_outside(void);               /* not in any function */

/* --- other names --- */
int sym_visible_func(const char *name);
int sym_host_func(const char *name);
bool sym_host_owns(const char *name);
int sym_host_const(const char *name);

/* --- tokens --- */
bool tok_is(const char *punct);
bool tok_word(const char *word);
const char *tok_desc(void);
void tok_expect(const char *punct);
bool tok_accept(const char *punct);

/* --- nodes and warnings --- */
int node_new(NodeKind kind, int line, int col);

/* Appends items to a chain through Node.next. */
typedef struct {
    int first, last;
} NodeList;
void node_append(NodeList *list, int node);

void parse_warn(int line, int col, const char *fmt, ...);

#endif
