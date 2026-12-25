#ifndef RATOS_VM_TYPES_H
#define RATOS_VM_TYPES_H

#include "vm/program.h"

/* Internal to the parser: the types a program names, with its structs,
 * enums and typedefs. Names are seen by the file that declares them; a
 * struct may come from the same header in several files. */

void types_unit_begin(void);

bool at_type(void);        /* the current token starts a type */
VmType parse_base(void);   /* int, char, struct S, a typedef...; "const" is skipped */
VmType parse_stars(VmType base); /* the '*' of one declarator */
VmType parse_type(void);   /* both */
/* "(*name)(int, int)", after a type and its '(': a pointer to a function. Or
 * "(*name)[3]": a pointer to a whole array. */
typedef struct {
    char name[VM_NAME_BYTES]; /* "" when it may have none */
    VmType type;
    bool fixed;               /* "(*const name)" */
    bool sized;               /* "(*name[4])": an array of them; length 0 for "[]" */
    int length;
    int line, col;
} Callback;
void parse_callback(VmType returns, bool named, Callback *out);
VmType callback_type(const FuncEntry *fn); /* of the address of this function */
bool parse_ellipsis(void);  /* "..." */

void parse_typedef(void);  /* after the word, up to its ';' */

const char *type_name(VmType t);
int type_alignment(VmType t);
int type_bytes(VmType t);  /* stops the program for void and unfinished structs */
VmType pointer_to(VmType t, int line, int col);
VmType row_of(VmType element, int length); /* the array itself, as in "int (*p)[3]" */
/* What "int v[]" or, with a row, "int m[][row]" is as an address. */
VmType pointer_to_first(VmType t, int row, int line, int col);
/* A type with no name after it, as in sizeof and casts; "int (*)[3]" too. */
VmType parse_type_name(int *length); /* length: of "int (*[4])(int)", else 1 */
const VmField *type_field(VmType t, const char *name); /* NULL if there is none */

/* A constant of an enum. False if the name is not one. */
bool type_constant(const char *name, int32_t *value);

/* "[4]", "[]" or "[8][8]" after a name; length 0 for "[]". */
void parse_dimensions(int *length, int *row);

#endif
