#ifndef RATOS_VM_PROGRAM_H
#define RATOS_VM_PROGRAM_H

#include "vm/source.h"

/* Internal to the RatVM: the compiled program, the only thing the parser
 * hands to the machine. Fixed arrays: a program can be refused for being
 * too big, but it never takes memory from the game. */

/* A type is a base and how many '*' follow it: base * 4 + stars. */
typedef int VmType;

enum {
    BASE_VOID, BASE_INT, BASE_CHAR, BASE_UINT, BASE_BOOL, BASE_SHORT, BASE_USHORT, BASE_LONG, BASE_ULONG, BASE_FLOAT, BASE_DOUBLE,
    BASE_STRUCT,   /* BASE_STRUCT + i is vm_prog.structs[i] */
    /* A player's record keeps hashes of these numbers: new ones go last. */
    BASE_FUNC = BASE_STRUCT + VM_MAX_STRUCTS, /* BASE_FUNC + i: the address of a function like vm_prog.funcs[VM_MAX_FUNCS + i] */
    BASE_UCHAR = BASE_FUNC + VM_MAX_FUNCS,
    BASE_ROW,      /* BASE_ROW + i: the whole array vm_prog.rows[i], always behind a pointer */
};

enum {
    T_VOID = BASE_VOID * 4, T_VOID_PTR,
    T_INT = BASE_INT * 4, T_INT_PTR, T_INT_PTR2,
    T_CHAR = BASE_CHAR * 4, T_CHAR_PTR, T_CHAR_PTR2,
    T_BOOL = BASE_BOOL * 4, T_BOOL_PTR, T_BOOL_PTR2,
    T_UINT = BASE_UINT * 4, T_UINT_PTR, T_UINT_PTR2,
    T_SHORT = BASE_SHORT * 4, T_USHORT = BASE_USHORT * 4,
    T_LONG = BASE_LONG * 4, T_ULONG = BASE_ULONG * 4,
    T_FLOAT = BASE_FLOAT * 4, T_DOUBLE = BASE_DOUBLE * 4,
    T_UCHAR = BASE_UCHAR * 4,
    T_SIZE = T_UINT, /* size_t */
    VM_MAX_STARS = 2,
};

static inline bool vm_is_pointer(VmType t) { return t % 4 > 0; }
static inline bool vm_is_struct(VmType t) { return t % 4 == 0 && t / 4 >= BASE_STRUCT && t / 4 < BASE_FUNC; }
static inline bool vm_is_callback(VmType t) { return t % 4 == 0 && t / 4 >= BASE_FUNC && t / 4 < BASE_UCHAR; }
static inline bool vm_is_row(VmType t) { return t % 4 == 0 && t / 4 >= BASE_ROW; }
static inline bool vm_is_byte(VmType t) { return t == T_CHAR || t == T_BOOL || t == T_UCHAR; }
static inline bool vm_real(VmType t) { return t == T_FLOAT || t == T_DOUBLE; }
static inline bool vm_is_short(VmType t) { return t == T_SHORT || t == T_USHORT; }
static inline bool vm_is_long(VmType t) { return t == T_LONG || t == T_ULONG; }
static inline bool vm_is_number(VmType t) { return t == T_INT || vm_is_byte(t) || t == T_UINT || vm_is_short(t) || vm_is_long(t); }
static inline bool vm_arithmetic(VmType t) { return vm_is_number(t) || vm_real(t); }
static inline int vm_scalar_bytes(VmType t) { return vm_is_byte(t) ? 1 : vm_is_short(t) ? 2 : t == T_DOUBLE ? 8 : 4; }
static inline bool vm_unsigned_rank(VmType t) { return t == T_UINT || t == T_ULONG; }
static inline VmType vm_promote(VmType t) { return vm_is_byte(t) || vm_is_short(t) ? T_INT : t; }
/* The same integer, with a sign: C lets each one read the other's memory. */
static inline VmType vm_signed(VmType t) { return t == T_UINT ? T_INT : t == T_USHORT ? T_SHORT : t == T_ULONG ? T_LONG : t; }
/* True if "(want)p", with p of type got, sees one kind of number as another
 * through its address, which strict aliasing forbids. Bytes may see all. */
static inline bool vm_puns(VmType want, VmType got)
{
    const VmType a = want - 1, b = got - 1;
    return vm_is_pointer(want) && vm_is_pointer(got) && vm_arithmetic(a) && vm_arithmetic(b) &&
           !vm_is_byte(a) && !vm_is_byte(b) && vm_signed(a) != vm_signed(b);
}

typedef enum {
    OP_NONE,
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_NE, OP_AND, OP_OR,
    OP_BAND, OP_BOR, OP_XOR, OP_SHL, OP_SHR,
} BinOp;

/* Integer promotions for the two 32-bit ranks. A shift takes its
 * result type from the promoted left operand alone. */
static inline bool vm_unsigned_op(BinOp op, VmType left, VmType right)
{
    return vm_unsigned_rank(left) || (op != OP_SHL && op != OP_SHR && vm_unsigned_rank(right));
}

/* ILP32: signed long cannot represent every unsigned int. */
static inline VmType vm_common(BinOp op, VmType left, VmType right)
{
    if (left == T_DOUBLE || right == T_DOUBLE) return T_DOUBLE;
    if (left == T_FLOAT || right == T_FLOAT) return T_FLOAT;
    if (op == OP_SHL || op == OP_SHR) return vm_promote(left);
    bool uns = vm_unsigned_op(op, left, right);
    if (vm_is_long(left) || vm_is_long(right)) return uns ? T_ULONG : T_LONG;
    return uns ? T_UINT : T_INT;
}

typedef enum {
    N_NUM,      /* value */
    N_VAR,      /* the value in slot */
    N_ADDR,     /* the address of slot */
    N_STATIC,   /* value: the address of a global or of a quoted text */
    N_LOAD,     /* the value at address a; of a struct, its address */
    N_FIELD,    /* the address a of a struct, moved to the field at byte value */
    N_OFFSET,   /* pointer a moved by b elements of value bytes; op OP_ADD or OP_SUB */
    N_DISTANCE, /* elements of value bytes between pointers a and b */
    N_CAST,     /* a as another type; value: 1 if strict aliasing forbids it */
    N_BIN, N_NEG, N_NOT,
    N_COND,     /* a ? b : c */
    N_SET,      /* slot op= a, as a value; the old one when value is 1 (x++) */
    N_PUT,      /* *a op= b, the same way */
    N_CALL,     /* value: function index; b: arguments */
    N_HOST,     /* value: host function index; b: arguments */
    N_LIB,      /* value: index in lib.h; b: arguments */
    N_ALLOC,    /* value: AllocKind; a: count, b: size or -1; ALLOC_RESIZED, a: address, b: size */
    N_FREE,     /* a: address */
    S_DECL,     /* slot, cells, name; a: initializer; b: S_INIT list; d: next declarator */
    S_INIT,     /* a, or the text fmt, at byte value of what is being declared */
    S_ASSIGN,   /* slot op= a */
    S_STORE,    /* *a op= b */
    S_PRINTF, S_IF, S_WHILE, S_FOR, S_BLOCK, S_RETURN, S_CALL,
    S_DO,       /* body b, then condition a */
    S_BREAK, S_CONTINUE,
    S_COPY,     /* the struct at address a = the one at b; value: bytes */
    S_SWITCH,   /* a: value; b: statements and their S_CASE labels */
    S_CASE,     /* value; listed when it is the default */
    /* A player's record keeps hashes of these numbers: new kinds go last. */
    S_LABEL,    /* name; a: the statement it marks; listed when a goto uses it */
    S_GOTO,     /* name; value: its S_LABEL */
    N_THREAD,   /* value: ThreadCall; b: arguments */
    N_VARARG,   /* value: VarCall; a: address of the va_list; b: of the one it copies */
} NodeKind;

/* Which function asked, in the value of N_ALLOC. */
typedef enum { ALLOC_PLAIN, ALLOC_ZEROED, ALLOC_RESIZED } AllocKind;

typedef struct {
    NodeKind kind;
    VmType type;        /* of the value; S_DECL: of one element */
    int file;
    int line;
    int col;
    BinOp op;
    int32_t value;
    double real;
    int slot;
    int result;         /* N_CALL: frame slot of the record it returns, or -1 */
    int cells;          /* S_DECL: elements; N_OFFSET: how many there are to index, if known */
    int bytes;          /* S_DECL */
    int row;            /* S_DECL: elements in each row of a matrix */
    VmType record;      /* N_FIELD: the struct */
    int field;          /* N_FIELD: index in it */
    int limit;          /* an address inside a struct or a matrix: elements from there on; S_DECL: length */
    int whole;          /* an array used as an address: its size in bytes, for sizeof */
    bool array;         /* S_DECL */
    bool strict;        /* N_OFFSET: one past the end is already out of bounds */
    bool listed;        /* S_DECL: has a {...} or text initializer; N_SET, N_PUT: in parentheses */
    int a, b, c, d;     /* children; -1 when absent */
    int next;           /* next statement, or next argument; -1 at the end */
    int last;           /* of a statement: the last node inside it, for goto */
    bool indirect;      /* N_CALL: a is the function's address; value, a signature */
    int argc;           /* S_PRINTF, N_CALL, N_HOST: number of arguments */
    char fmt[256];      /* S_PRINTF: format string */
    char name[VM_NAME_BYTES]; /* S_DECL: variable name; S_LABEL, S_GOTO: label */
} Node;

typedef struct {
    char name[VM_NAME_BYTES];
    VmType type;
    bool fixed;         /* a const pointer to a function */
    int slot;           /* record arguments may occupy several cells */
} Param;

typedef struct {
    char name[VM_NAME_BYTES];
    VmType type;        /* of one element */
    int length, row;    /* 0 when it is not an array, or not a matrix */
    bool flexible;      /* "int v[]", the last one: as long as its block */
    int offset;         /* bytes from the start of the struct */
} VmField;

typedef struct {
    char name[VM_NAME_BYTES];   /* the tag, or the typedef's name */
    int alignment;      /* strictest member, including nested records */
    bool is_union;      /* members share the same storage */
    bool flexible;      /* its last field is */
    VmField fields[VM_MAX_FIELDS];
    int field_count;
    int bytes;          /* 0 while only mentioned */
    int file, line;
} VmStruct;

/* What "int (*p)[3]" points to, and each row of a matrix: a whole array.
 * The same one is kept once, so equal types have equal numbers. */
typedef struct {
    VmType type;        /* of each element, which may be another array */
    int length;
} VmRow;

/* A variable outside functions, or a static one: lives from start to end. */
typedef struct {
    char name[VM_NAME_BYTES];
    VmType type;
    int length, row;
    int unit;           /* the only file that sees it, or -1 */
    int32_t address;
    int bytes;
    int inits;          /* S_INIT list; -1 without one */
    int file, line;
    bool defined;       /* false: only an extern was seen */
    bool used;
    int use_file, use_line, use_col;
} VmGlobal;

/* A text between quotes, as the program sees it: read-only memory. */
typedef struct {
    int32_t address;
    int first;          /* in VmProgram.texts */
    int bytes;          /* with its \0 */
} VmText;

typedef struct {
    char name[VM_NAME_BYTES];
    VmType returns;
    int param_count;
    bool variadic;     /* "..." after them */
    Param params[VM_MAX_PARAMS];  /* slots assigned when parsing the definition */
    int unit;          /* the only file that sees a static one, or -1 */
    int body;          /* block node, or -1 while only declared */
    int cells;         /* of its frame */
    int file, line, col;          /* where it was defined (or declared) */
    bool used;
    int use_file, use_line, use_col; /* first call, for "undefined reference" */
} FuncEntry;

static inline bool same_callback(const FuncEntry *a, const FuncEntry *b)
{
    if (a->returns != b->returns || a->param_count != b->param_count || a->variadic != b->variadic) return false;
    for (int i = 0; i < a->param_count; ++i) {
        if (a->params[i].type != b->params[i].type) return false;
    }
    return true;
}

typedef struct {
    Node nodes[VM_MAX_NODES];
    int node_count;
    /* The upper half contains only the signatures pointers to functions
     * have, outside func_count. No name lookup or call can target one. */
    FuncEntry funcs[2 * VM_MAX_FUNCS];
    int signature_count;
    int func_count;
    VmStruct structs[VM_MAX_STRUCTS];
    int struct_count;
    VmRow rows[VM_MAX_ROWS];
    int row_count;
    VmGlobal globals[VM_MAX_GLOBALS];
    int global_count;
    int global_cells;
    VmText text_at[VM_MAX_TEXTS];
    int text_count;
    int text_cells;
    char texts[VM_TEXT_BYTES];
    int text_bytes;
    const VmHost *host;
    VmDiag warnings[VM_MAX_WARNINGS]; /* never stop the program */
    int warning_count;
} VmProgram;

extern VmProgram vm_programs[2];
#define vm_prog (vm_programs[vm_slot])

static inline Node *vm_node(int node)
{
    return &vm_prog.nodes[node];
}

/* What a pointer to a function holds: never a native address, and never 0. */
enum { VM_CODE_STEP = 16 };
static inline int32_t vm_code_address(int func) { return VM_CODE_BASE + func * VM_CODE_STEP; }
/* The function there, or -1. */
static inline int vm_code_function(int32_t address)
{
    const int32_t at = address - VM_CODE_BASE;
    return address >= VM_CODE_BASE && at % VM_CODE_STEP == 0 && at / VM_CODE_STEP < vm_prog.func_count ? at / VM_CODE_STEP : -1;
}

static inline const FuncEntry *vm_signature(VmType callback)
{
    return &vm_prog.funcs[VM_MAX_FUNCS + callback / 4 - BASE_FUNC];
}

static inline const VmRow *vm_row(VmType t)
{
    return &vm_prog.rows[t / 4 - BASE_ROW];
}

static inline bool vm_points_to_row(VmType t) { return vm_is_pointer(t) && vm_is_row(t - 1); }

static inline int vm_type_bytes(VmType t)
{
    int count = 1;
    for (; vm_is_row(t); t = vm_row(t)->type) {
        count *= vm_row(t)->length;
    }
    return count * (vm_is_struct(t) ? vm_prog.structs[t / 4 - BASE_STRUCT].bytes : vm_scalar_bytes(t));
}

int vm_lookup_func(const char *name, int unit); /* as that file sees it; index or -1 */
void vm_copy_name(char *dst, const char *src);

#endif
